#include <fmt/core.h>

#include <chrono>
#include <filesystem>
#include <thread>
#include <opencv2/opencv.hpp>

#include "calibration/board_detection.hpp"
#include "io/camera.hpp"
#include "tools/exiter.hpp"
#include "tools/img_tools.hpp"
#include "tools/logger.hpp"
#include "tools/math_tools.hpp"

const std::string keys =
  "{help h usage ? |                                  | 输出命令行参数说明}"
  "{@config-path   | configs/calibration_chessboard.yaml | 标定配置路径}"
  "{output-folder o| assets/calib_chessboard         | 标定图片输出目录}";

int main(int argc, char * argv[])
{
  cv::CommandLineParser cli(argc, argv, keys);
  if (cli.has("help")) {
    cli.printMessage();
    return 0;
  }

  auto config_path = cli.get<std::string>(0);
  auto output_folder = cli.get<std::string>("output-folder");
  auto yaml = YAML::LoadFile(config_path);
  auto board = calibration::load_board_config(yaml);

  std::filesystem::create_directories(output_folder);

  tools::Exiter exiter;
  io::Camera camera(config_path);

  int count = 0;
  while (std::filesystem::exists(
    fmt::format("{}/{}.jpg", output_folder, count + 1)))
    ++count;

  cv::Mat img;
  std::chrono::steady_clock::time_point timestamp;

  std::vector<cv::Point2f> last_points;
  bool last_success = false;
  double last_detect_ms = 0.0;
  int frame_count = 0;

  // 预览限速 60fps，避免以相机全速刷新造成 X11 拥塞和界面卡顿
  const auto frame_interval = std::chrono::milliseconds(16);
  auto next_frame_time = std::chrono::steady_clock::now();
  int fps_frames = 0;
  auto fps_time = std::chrono::steady_clock::now();

  while (!exiter.exit()) {
    auto now = std::chrono::steady_clock::now();
    if (next_frame_time > now) std::this_thread::sleep_until(next_frame_time);
    next_frame_time = std::chrono::steady_clock::now() + frame_interval;

    camera.read(img, timestamp);
    if (img.empty()) continue;

    // 预览固定半分辨率，保证界面流畅
    cv::Mat preview;
    cv::resize(img, preview, {}, 0.5, 0.5);

    // 检测降频：半分辨率 + 每 10 帧一次（约 10Hz），避免阻塞预览
    if (frame_count++ % 10 == 0) {
      auto t_detect = std::chrono::steady_clock::now();
      last_success = calibration::detect_board(preview, board, last_points);
      last_detect_ms = tools::delta_time(std::chrono::steady_clock::now(), t_detect) * 1e3;
      tools::logger()->debug(
        "[capture_calib] detect {:.1f} ms, success={}", last_detect_ms, last_success);
    }

    if (last_success) {
      cv::drawChessboardCorners(preview, board.pattern_size, last_points, true);
    }
    tools::draw_text(
      preview,
      fmt::format(
        "{} {}x{} spacing {:.2f}mm  image {}x{}  detect {:.0f}ms",
        last_success ? "DETECTED" : "NOT DETECTED", board.pattern_size.width,
        board.pattern_size.height, board.spacing_mm, img.cols, img.rows, last_detect_ms),
      {20, 35}, last_success ? cv::Scalar(0, 255, 0) : cv::Scalar(0, 0, 255));
    tools::draw_text(
      preview, "s: save valid image    q: quit", {20, 70}, cv::Scalar(255, 255, 255));

    cv::imshow("camera calibration", preview);
    // 预览帧率统计
    ++fps_frames;
    auto fps_dt = tools::delta_time(std::chrono::steady_clock::now(), fps_time);
    if (fps_dt > 2.0) {
      tools::logger()->debug("[capture_calib] preview {:.1f} fps", fps_frames / fps_dt);
      fps_frames = 0;
      fps_time = std::chrono::steady_clock::now();
    }

    auto key = cv::waitKey(1);

    if (key == 'q') break;
    if (key != 's') continue;

    // 保存前用全分辨率重新检测，确保存档图片确实包含棋盘格
    std::vector<cv::Point2f> full_points;
    if (!calibration::detect_board(img, board, full_points)) {
      tools::logger()->warn("Calibration board not detected; image not saved.");
      continue;
    }

    auto image_path = fmt::format("{}/{}.jpg", output_folder, ++count);
    cv::imwrite(image_path, img);
    tools::logger()->info(
      "[{}] Saved {} ({}x{})", count, image_path, img.cols, img.rows);
  }

  return 0;
}
