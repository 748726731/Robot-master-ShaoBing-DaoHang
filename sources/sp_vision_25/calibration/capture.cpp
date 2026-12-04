#include <fmt/core.h>

#include <chrono>
#include <filesystem>
#include <fstream>
#include <thread>
#include <opencv2/opencv.hpp>

#include "calibration/board_detection.hpp"
#include "io/camera.hpp"
#include "io/gimbal/gimbal.hpp"
#include "tools/img_tools.hpp"
#include "tools/logger.hpp"
#include "tools/math_tools.hpp"

const std::string keys =
  "{help h usage ?  |                          | 输出命令行参数说明}"
  "{@config-path c  | configs/calibration.yaml | yaml配置文件路径 }"
  "{output-folder o |      assets/img_with_q   | 输出文件夹路径   }";

void write_q(const std::string q_path, const Eigen::Quaterniond & q)
{
  std::ofstream q_file(q_path);
  Eigen::Vector4d xyzw = q.coeffs();
  // 输出顺序为wxyz
  q_file << fmt::format("{} {} {} {}", xyzw[3], xyzw[0], xyzw[1], xyzw[2]);
  q_file.close();
}

void capture_loop(const std::string & config_path, const std::string & output_folder)
{
  auto yaml = YAML::LoadFile(config_path);
  auto board = calibration::load_board_config(yaml);
  auto R_data = yaml["R_gimbal2imubody"].as<std::vector<double>>();
  Eigen::Matrix<double, 3, 3, Eigen::RowMajor> R_gimbal2imubody(R_data.data());

  io::Gimbal gimbal(config_path);
  io::Camera camera(config_path);
  cv::Mat img;
  std::chrono::steady_clock::time_point timestamp;

  int count = 0;

  // 预览限速 60fps；检测在半分辨率上每 10 帧做一次，避免界面卡顿
  const auto frame_interval = std::chrono::milliseconds(16);
  auto next_frame_time = std::chrono::steady_clock::now();
  std::vector<cv::Point2f> last_points;
  bool last_success = false;
  int frame_count = 0;

  while (true) {
    auto now = std::chrono::steady_clock::now();
    if (next_frame_time > now) std::this_thread::sleep_until(next_frame_time);
    next_frame_time = std::chrono::steady_clock::now() + frame_interval;

    camera.read(img, timestamp);
    Eigen::Quaterniond q = gimbal.q(timestamp);

    cv::Mat preview;
    cv::resize(img, preview, {}, 0.5, 0.5);

    // 原始 IMU 欧拉角 + 按 R_gimbal2imubody 转换后的云台欧拉角
    Eigen::Vector3d zyx = tools::eulers(q, 2, 1, 0) * 57.3;  // degree
    Eigen::Matrix3d R_imubody2imuabs = q.toRotationMatrix();
    Eigen::Matrix3d R_gimbal2world =
      R_gimbal2imubody.transpose() * R_imubody2imuabs * R_gimbal2imubody;
    Eigen::Vector3d gpr = tools::eulers(R_gimbal2world, 2, 1, 0) * 57.3;  // degree

    if (frame_count++ % 10 == 0) {
      last_success = calibration::detect_board(preview, board, last_points);
    }
    if (last_success) {
      cv::drawChessboardCorners(preview, board.pattern_size, last_points, true);
    }
    tools::draw_text(
      preview, fmt::format("raw   Z {:.1f}  Y {:.1f}  X {:.1f}", zyx[0], zyx[1], zyx[2]),
      {20, 25}, {0, 0, 255});
    tools::draw_text(
      preview,
      fmt::format("gimbal yaw {:.1f}  pitch {:.1f}  roll {:.1f}", gpr[0], gpr[1], gpr[2]),
      {20, 50}, {0, 255, 0});
    tools::draw_text(
      preview, last_success ? "DETECTED" : "NOT DETECTED", {20, 75},
      last_success ? cv::Scalar(0, 255, 0) : cv::Scalar(0, 0, 255));

    cv::imshow("Press s to save, q to quit", preview);
    auto key = cv::waitKey(1);
    if (key == 'q') break;
    if (key != 's') continue;

    // 保存前用全分辨率复检，确保存档帧确实包含标定板
    std::vector<cv::Point2f> full_points;
    if (!calibration::detect_board(img, board, full_points)) {
      tools::logger()->warn("标定板未检测到，本次不保存");
      continue;
    }

    count++;
    auto img_path = fmt::format("{}/{}.jpg", output_folder, count);
    auto q_path = fmt::format("{}/{}.txt", output_folder, count);
    cv::imwrite(img_path, img);
    write_q(q_path, q);
    tools::logger()->info("[{}] Saved in {}", count, output_folder);
  }

  // 离开该作用域时，camera和cboard会自动关闭
}

int main(int argc, char * argv[])
{
  // 读取命令行参数
  cv::CommandLineParser cli(argc, argv, keys);
  if (cli.has("help")) {
    cli.printMessage();
    return 0;
  }
  auto config_path = cli.get<std::string>(0);
  auto output_folder = cli.get<std::string>("output-folder");

  // 新建输出文件夹
  std::filesystem::create_directory(output_folder);

  auto yaml = YAML::LoadFile(config_path);
  auto board = calibration::load_board_config(yaml);
  tools::logger()->info(
    "标定板 {}x{}，间距 {:.2f} mm", board.pattern_size.width, board.pattern_size.height,
    board.spacing_mm);
  // 主循环，保存图片和对应四元数
  capture_loop(config_path, output_folder);

  tools::logger()->warn("注意四元数输出顺序为wxyz");

  return 0;
}
