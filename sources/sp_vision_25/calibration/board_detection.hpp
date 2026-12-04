#ifndef CALIBRATION__BOARD_DETECTION_HPP
#define CALIBRATION__BOARD_DETECTION_HPP

#include <yaml-cpp/yaml.h>

#include <opencv2/opencv.hpp>
#include <stdexcept>
#include <string>
#include <vector>

namespace calibration
{

enum class BoardType
{
  chessboard,
  circles
};

struct BoardConfig
{
  BoardType type;
  cv::Size pattern_size;
  double spacing_mm;
};

inline BoardConfig load_board_config(const YAML::Node & yaml)
{
  if (!yaml["pattern_cols"] || !yaml["pattern_rows"]) {
    throw std::runtime_error("Missing pattern_cols or pattern_rows");
  }

  auto type_name = yaml["board_type"] ? yaml["board_type"].as<std::string>() : "circles";
  BoardType type;
  double spacing_mm;

  if (type_name == "chessboard") {
    type = BoardType::chessboard;
    if (!yaml["square_size_mm"]) {
      throw std::runtime_error("Missing square_size_mm for chessboard calibration");
    }
    spacing_mm = yaml["square_size_mm"].as<double>();
  } else if (type_name == "circles") {
    type = BoardType::circles;
    if (!yaml["center_distance_mm"]) {
      throw std::runtime_error("Missing center_distance_mm for circle-grid calibration");
    }
    spacing_mm = yaml["center_distance_mm"].as<double>();
  } else {
    throw std::runtime_error("Unknown board_type: " + type_name);
  }

  if (spacing_mm <= 0) throw std::runtime_error("Calibration board spacing must be positive");

  return {
    type,
    cv::Size(yaml["pattern_cols"].as<int>(), yaml["pattern_rows"].as<int>()),
    spacing_mm};
}

inline std::vector<cv::Point3f> board_object_points(const BoardConfig & board)
{
  std::vector<cv::Point3f> points;
  points.reserve(static_cast<std::size_t>(board.pattern_size.area()));
  for (int row = 0; row < board.pattern_size.height; ++row) {
    for (int col = 0; col < board.pattern_size.width; ++col) {
      points.emplace_back(
        static_cast<float>(col * board.spacing_mm),
        static_cast<float>(row * board.spacing_mm), 0.0F);
    }
  }
  return points;
}

inline bool detect_board(
  const cv::Mat & image, const BoardConfig & board, std::vector<cv::Point2f> & points)
{
  cv::Mat gray;
  if (image.channels() == 3) {
    cv::cvtColor(image, gray, cv::COLOR_BGR2GRAY);
  } else {
    gray = image;
  }

  bool success;
  if (board.type == BoardType::circles) {
    success = cv::findCirclesGrid(gray, board.pattern_size, points, cv::CALIB_CB_SYMMETRIC_GRID);
  } else {
    // SB 算法比经典 findChessboardCorners 快一个数量级（自带亚像素优化），
    // 避免采集界面因单帧检测耗时过长而迟迟不刷新。
    success = cv::findChessboardCornersSB(
      gray, board.pattern_size, points, cv::CALIB_CB_NORMALIZE_IMAGE);

    if (!success) {
      // 兜底：经典算法 + FAST_CHECK，无棋盘格时可快速返回
      success = cv::findChessboardCorners(
        gray, board.pattern_size, points,
        cv::CALIB_CB_ADAPTIVE_THRESH | cv::CALIB_CB_NORMALIZE_IMAGE | cv::CALIB_CB_FAST_CHECK);
    }

    if (success) {
      cv::cornerSubPix(
        gray, points, cv::Size(11, 11), cv::Size(-1, -1),
        cv::TermCriteria(cv::TermCriteria::EPS + cv::TermCriteria::COUNT, 30, 0.01));
    }
  }
  return success;
}

}  // namespace calibration

#endif  // CALIBRATION__BOARD_DETECTION_HPP
