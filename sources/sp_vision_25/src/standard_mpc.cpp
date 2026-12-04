#include <fmt/core.h>

#include <chrono>
#include <cmath>
#include <cstdio>
#include <string>
#include <opencv2/opencv.hpp>
#include <thread>

#include "io/camera.hpp"
#include "io/dm_imu/dm_imu.hpp"
#include "tasks/auto_aim/aimer.hpp"
#include "tasks/auto_aim/multithread/commandgener.hpp"
#include "tasks/auto_aim/multithread/mt_detector.hpp"
#include "tasks/auto_aim/shooter.hpp"
#include "tasks/auto_aim/solver.hpp"
#include "tasks/auto_aim/tracker.hpp"
#include "tasks/auto_buff/buff_aimer.hpp"
#include "tasks/auto_buff/buff_detector.hpp"
#include "tasks/auto_buff/buff_solver.hpp"
#include "tasks/auto_buff/buff_target.hpp"
#include "tasks/auto_buff/buff_type.hpp"
#include "tools/exiter.hpp"
#include "tools/img_tools.hpp"
#include "tools/logger.hpp"
#include "tools/math_tools.hpp"
#include "tools/plotter.hpp"
#include "tools/recorder.hpp"

const std::string keys =
  "{help h usage ? | | 输出命令行参数说明}"
  "{@config-path   | | yaml配置文件路径 }";

using namespace std::chrono_literals;

namespace
{
// 2 秒窗口的均值/标准差/极值，用于区分“稳态偏差”和“云台振荡/时间错位”
struct RunningStats
{
  int n = 0;
  double sum = 0.0;
  double sumsq = 0.0;
  double min_v = 1e9;
  double max_v = -1e9;

  void add(double x)
  {
    n++;
    sum += x;
    sumsq += x * x;
    if (x < min_v) min_v = x;
    if (x > max_v) max_v = x;
  }

  double mean() const { return n > 0 ? sum / n : 0.0; }

  double stddev() const
  {
    if (n <= 0) return 0.0;
    double var = sumsq / n - mean() * mean();
    return std::sqrt(var > 0.0 ? var : 0.0);
  }

  void reset()
  {
    n = 0;
    sum = 0.0;
    sumsq = 0.0;
    min_v = 1e9;
    max_v = -1e9;
  }
};
}  // namespace

int main(int argc, char * argv[])
{
  cv::CommandLineParser cli(argc, argv, keys);
  auto config_path = cli.get<std::string>("@config-path");
  if (cli.has("help") || !cli.has("@config-path")) {
    cli.printMessage();
    return 0;
  }

  tools::Exiter exiter;
  tools::Plotter plotter;
  tools::Recorder recorder;

  io::Gimbal gimbal(config_path);
  io::Camera camera(config_path);

  auto_aim::YOLO yolo(config_path, false);
  auto_aim::Solver solver(config_path);
  auto_aim::Tracker tracker(config_path, solver);
  auto_aim::Planner planner(config_path);

  tools::ThreadSafeQueue<std::optional<auto_aim::Target>, true> target_queue(1);
  target_queue.push(std::nullopt);

  auto_buff::Buff_Detector buff_detector(config_path);
  auto_buff::Solver buff_solver(config_path);
  auto_buff::SmallTarget buff_small_target;
  auto_buff::BigTarget buff_big_target;
  auto_buff::Aimer buff_aimer(config_path);

  cv::Mat img;
  Eigen::Quaterniond q;
  std::chrono::steady_clock::time_point t;

  std::atomic<bool> quit = false;

  std::atomic<io::GimbalMode> mode{io::GimbalMode::IDLE};
  auto last_mode{io::GimbalMode::IDLE};

  // 供 plan 线程打印：IMU 解算的实际 yaw/pitch（世界系）
  std::atomic<double> latest_q_yaw{0.0};
  std::atomic<double> latest_q_pitch{0.0};

  auto plan_thread = std::thread([&]() {
    auto t0 = std::chrono::steady_clock::now();
    uint16_t last_bullet_count = 0;

    // 2 秒统计：区分稳态偏差与振荡/时间戳错位
    static RunningStats dyaw_stats;
    static RunningStats dpitch_stats;
    static RunningStats qdyaw_stats;
    static RunningStats qdpitch_stats;
    static RunningStats qg_yaw_stats;
    static auto last_follow_stat = std::chrono::steady_clock::now();

    while (!quit) {
      if (!target_queue.empty() && mode == io::GimbalMode::AUTO_AIM) {
        auto target = target_queue.front();
        auto gs = gimbal.state();
        auto plan = planner.plan(target, gs.bullet_speed);

        gimbal.send(
          plan.control, plan.fire, plan.yaw, plan.yaw_vel, plan.yaw_acc, plan.pitch, plan.pitch_vel,
          plan.pitch_acc);

        const double q_yaw_now = latest_q_yaw.load();
        const double q_pitch_now = latest_q_pitch.load();

        // 只统计真正有目标且在下发控制的帧；否则 mode=0/plan.yaw=0 会把统计均值污染成 -0.28
        if (target.has_value() && plan.control) {
          dyaw_stats.add(plan.yaw - gs.yaw);
          dpitch_stats.add(plan.pitch - gs.pitch);
          qdyaw_stats.add(plan.yaw - q_yaw_now);
          qdpitch_stats.add(plan.pitch - q_pitch_now);
          qg_yaw_stats.add(q_yaw_now - gs.yaw);
        }

        auto now_stat = std::chrono::steady_clock::now();
        if (now_stat - last_follow_stat >= 2s) {
          if (dyaw_stats.n > 0) {
            fmt::print(
              "[followstat] n={} | dyaw(cmd-gimbal) mean={:+.4f} std={:.4f} "
              "min={:+.4f} max={:+.4f} | dpitch(cmd-gimbal) mean={:+.4f} std={:.4f} | "
              "dyaw(cmd-q) mean={:+.4f} std={:.4f} | q-gimbal_yaw mean={:+.4f} "
              "std={:.4f}\n",
              dyaw_stats.n, dyaw_stats.mean(), dyaw_stats.stddev(), dyaw_stats.min_v,
              dyaw_stats.max_v, dpitch_stats.mean(), dpitch_stats.stddev(), qdyaw_stats.mean(),
              qdyaw_stats.stddev(), qg_yaw_stats.mean(), qg_yaw_stats.stddev());
            std::fflush(stdout);
          }
          dyaw_stats.reset();
          dpitch_stats.reset();
          qdyaw_stats.reset();
          qdpitch_stats.reset();
          qg_yaw_stats.reset();
          last_follow_stat = now_stat;
        }

        // 诊断：串口实际发送值 + 跟随误差
        static auto last_plan_dbg = std::chrono::steady_clock::now();
        auto now_plan_dbg = std::chrono::steady_clock::now();
        if (now_plan_dbg - last_plan_dbg >= 200ms) {
          const double dyaw = plan.yaw - gs.yaw;
          const double dpitch = plan.pitch - gs.pitch;
          constexpr double FOLLOW_THRESH = 0.02;  // rad, 约 1.15°
          const bool follow_ok = target.has_value() && plan.control &&
                                 std::abs(dyaw) < FOLLOW_THRESH &&
                                 std::abs(dpitch) < FOLLOW_THRESH;
          const char * follow_state =
            !target.has_value() ? "N/A" : !plan.control ? "NO_CTRL" : follow_ok ? "OK" : "LAG";
          // 与 Planner 内的兜底逻辑保持一致，便于确认实际参与弹道解算的弹速
          const double bullet_speed_used =
            (gs.bullet_speed < 10 || gs.bullet_speed > 30) ? 22 : gs.bullet_speed;

          fmt::print(
            "[send] mode={} target={} control={} fire={} "
            "bullet_speed={:.2f} used={:.2f} | yaw={:.4f} yaw_vel={:.4f} "
            "yaw_acc={:.4f} pitch={:.4f} pitch_vel={:.4f} pitch_acc={:.4f}\n",
            plan.control ? (plan.fire ? 2 : 1) : 0, target.has_value() ? 1 : 0,
            plan.control ? 1 : 0, plan.fire ? 1 : 0, gs.bullet_speed, bullet_speed_used,
            plan.yaw, plan.yaw_vel, plan.yaw_acc, plan.pitch, plan.pitch_vel, plan.pitch_acc);
          fmt::print(
            "[follow] {} dyaw={:+.4f} dpitch={:+.4f} thr={:.3f} | ref_yaw={:.4f} "
            "cmd_yaw={:.4f} gimbal_yaw={:.4f} q_yaw={:.4f} "
            "ref_pitch={:.4f} cmd_pitch={:.4f} gimbal_pitch={:.4f} q_pitch={:.4f}\n",
            follow_state, dyaw, dpitch, FOLLOW_THRESH, plan.target_yaw, plan.yaw, gs.yaw,
            q_yaw_now, plan.target_pitch, plan.pitch, gs.pitch, q_pitch_now);
          std::fflush(stdout);
          last_plan_dbg = now_plan_dbg;
        }

        std::this_thread::sleep_for(10ms);
      } else
        std::this_thread::sleep_for(200ms);
    }
  });

  while (!exiter.exit()) {
    mode = gimbal.mode();

    if (last_mode != mode) {
      tools::logger()->info("Switch to {}", gimbal.str(mode));
      last_mode = mode.load();
    }

    camera.read(img, t);
    auto q = gimbal.q(t);
    auto gs = gimbal.state();
    // IMU 解算的实际姿态，用于和 C 板反馈 yaw/pitch 对比
    const auto q_ypr = tools::eulers(q.toRotationMatrix(), 2, 1, 0);
    latest_q_yaw = q_ypr[0];
    latest_q_pitch = q_ypr[1];
    // recorder.record(img, q, t);  // 录像已关闭，避免写满磁盘
    solver.set_R_gimbal2world(q);

    /// 自瞄
    if (mode.load() == io::GimbalMode::AUTO_AIM) {
      auto armors = yolo.detect(img);

      // 记录 Tracker 过滤前的检测信息，用于判断是颜色过滤还是跟踪失败
      const std::size_t pre_armor_count = armors.size();
      std::string first_armor_info = "none";
      if (!armors.empty()) {
        const auto & a = armors.front();
        first_armor_info = fmt::format(
          "{}/{}/{} {:.2f}", auto_aim::COLORS[a.color], auto_aim::ARMOR_NAMES[a.name],
          auto_aim::ARMOR_TYPES[a.type], a.confidence);
      }

      // 无 GUI 的检测状态指示：检测到装甲板输出 1，否则持续输出 0
      static auto last_armor_status = std::chrono::steady_clock::now();
      auto now_status = std::chrono::steady_clock::now();
      if (now_status - last_armor_status >= 200ms) {
        if (armors.empty()) {
          fmt::print("[armor] 0\n");
        } else {
          const auto & a = armors.front();
          fmt::print(
            "[armor] 1 first={}/{}/{} conf={:.2f}\n", auto_aim::COLORS[a.color],
            auto_aim::ARMOR_NAMES[a.name], auto_aim::ARMOR_TYPES[a.type], a.confidence);
        }
        std::fflush(stdout);
        last_armor_status = now_status;
      }

      auto targets = tracker.track(armors, t);

      // 诊断：区分“YOLO 检到”和“Tracker 真正锁定”
      static auto last_track_dbg = std::chrono::steady_clock::now();
      auto now_track_dbg = std::chrono::steady_clock::now();
      if (now_track_dbg - last_track_dbg >= 200ms) {
        const bool track_ok = !targets.empty();
        if (track_ok) {
          const auto & t = targets.front();
          fmt::print(
            "[track] OK pre={} post={} targets={} first={} tracked={}/{}\n", pre_armor_count,
            armors.size(), targets.size(), first_armor_info, auto_aim::ARMOR_NAMES[t.name],
            auto_aim::ARMOR_TYPES[t.armor_type]);
        } else {
          fmt::print(
            "[track] LOST pre={} post={} targets=0 first={}\n", pre_armor_count, armors.size(),
            first_armor_info);
        }
        std::fflush(stdout);
        last_track_dbg = now_track_dbg;
      }

      if (!targets.empty())
        target_queue.push(targets.front());
      else
        target_queue.push(std::nullopt);
    }

    /// 打符
    else if (mode.load() == io::GimbalMode::SMALL_BUFF || mode.load() == io::GimbalMode::BIG_BUFF) {
      buff_solver.set_R_gimbal2world(q);

      auto power_runes = buff_detector.detect(img);

      buff_solver.solve(power_runes);

      auto_aim::Plan buff_plan;
      if (mode.load() == io::GimbalMode::SMALL_BUFF) {
        buff_small_target.get_target(power_runes, t);
        auto target_copy = buff_small_target;
        buff_plan = buff_aimer.mpc_aim(target_copy, t, gs, true);
      } else if (mode.load() == io::GimbalMode::BIG_BUFF) {
        buff_big_target.get_target(power_runes, t);
        auto target_copy = buff_big_target;
        buff_plan = buff_aimer.mpc_aim(target_copy, t, gs, true);
      }
      gimbal.send(
        buff_plan.control, buff_plan.fire, buff_plan.yaw, buff_plan.yaw_vel, buff_plan.yaw_acc,
        buff_plan.pitch, buff_plan.pitch_vel, buff_plan.pitch_acc);

    } else
      gimbal.send(false, false, 0, 0, 0, 0, 0, 0);
  }

  quit = true;
  if (plan_thread.joinable()) plan_thread.join();
  gimbal.send(false, false, 0, 0, 0, 0, 0, 0);

  return 0;
}