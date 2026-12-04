#include <fmt/core.h>

#include <chrono>
#include <opencv2/opencv.hpp>

#include "io/camera.hpp"
#include "tasks/auto_aim/aimer.hpp"
#include "tasks/auto_aim/solver.hpp"
#include "tasks/auto_aim/tracker.hpp"
#include "tasks/auto_aim/yolo.hpp"
#include "tools/exiter.hpp"
#include "tools/img_tools.hpp"
#include "tools/logger.hpp"
#include "tools/math_tools.hpp"

const std::string keys =
  "{help h usage ? |                    | 输出命令行参数说明}"
  "{@config-path   | configs/demo.yaml  | YAML 配置文件路径}"
  "{b bullet-speed | 27                 | 弹速，单位 m/s}";

int main(int argc, char * argv[])
{
  cv::CommandLineParser cli(argc, argv, keys);
  if (cli.has("help")) {
    cli.printMessage();
    return 0;
  }

  auto config_path = cli.get<std::string>(0);
  auto bullet_speed = cli.get<double>("bullet-speed");

  tools::Exiter exiter;
  io::Camera camera(config_path);

  auto_aim::YOLO yolo(config_path, true);
  auto_aim::Solver solver(config_path);
  auto_aim::Tracker tracker(config_path, solver);
  auto_aim::Aimer aimer(config_path);

  // Without a C board, assume a level camera with identity gimbal-to-world
  // orientation. This keeps execution possible for visual diagnostics only.
  solver.set_R_gimbal2world(Eigen::Quaterniond::Identity());
  const auto ypr = tools::eulers(solver.R_gimbal2world(), 2, 1, 0) * 57.3;

  cv::Mat img;
  std::chrono::steady_clock::time_point timestamp;

  while (!exiter.exit()) {
    camera.read(img, timestamp);
    if (img.empty()) continue;

    auto armors = yolo.detect(img);
    auto targets = tracker.track(armors, timestamp);
    auto command = aimer.aim(targets, timestamp, bullet_speed);

    // Raw YOLO keypoints, shown in yellow for direct comparison.
    for (const auto & armor : armors) {
      tools::draw_points(img, armor.points, {0, 255, 255});
    }

    // EKF-predicted armor positions, reprojected through the configured
    // camera intrinsics and hand-eye transform.
    if (!targets.empty()) {
      const auto & target = targets.front();
      for (const auto & xyza : target.armor_xyza_list()) {
        auto points =
          solver.reproject_armor(xyza.head(3), xyza[3], target.armor_type, target.name);
        tools::draw_points(img, points, {0, 255, 0});
      }

      if (aimer.debug_aim_point.valid) {
        const auto & aim_xyza = aimer.debug_aim_point.xyza;
        auto points =
          solver.reproject_armor(aim_xyza.head(3), aim_xyza[3], target.armor_type, target.name);
        tools::draw_points(img, points, {0, 0, 255});
      }
    }

    tools::draw_text(
      img, fmt::format("tracker: {}", tracker.state()), {10, 30}, {255, 255, 255});
    tools::draw_text(
      img, fmt::format("fixed yaw {:.1f} pitch {:.1f}", ypr[0], ypr[1]), {10, 60},
      {255, 255, 255});
    tools::draw_text(
      img,
      fmt::format(
        "command: {} yaw {:.2f} pitch {:.2f}", command.control, command.yaw * 57.3,
        command.pitch * 57.3),
      {10, 90}, {255, 255, 255});
    tools::draw_text(
      img, "yellow: raw detection  green: EKF  red: aim", {10, 120}, {255, 255, 255});

    cv::resize(img, img, {}, 0.5, 0.5);
    cv::imshow("reprojection", img);
    if (cv::waitKey(1) == 'q') break;
  }

  return 0;
}
