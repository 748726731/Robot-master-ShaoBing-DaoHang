#include <fmt/core.h>
#include <yaml-cpp/yaml.h>

#include <Eigen/Dense>  // 必须在opencv2/core/eigen.hpp上面
#include <fstream>
#include <opencv2/core/eigen.hpp>
#include <opencv2/opencv.hpp>

#include "calibration/board_detection.hpp"
#include "tools/img_tools.hpp"
#include "tools/math_tools.hpp"

const std::string keys =
  "{help h usage ? |                          | 输出命令行参数说明}"
  "{config-path c  | configs/calibration.yaml | yaml配置文件路径 }"
  "{no-wait n      | false                    | 不逐张显示图片/等待按键 }"
  "{dump-poses d   | false                    | 输出每张图的位姿数据（诊断） }"
  "{@input-folder  | assets/img_with_q        | 输入文件夹路径   }";

std::vector<cv::Point3f> centers_3d(const calibration::BoardConfig & board)
{
  std::vector<cv::Point3f> centers_3d;

  for (int i = 0; i < board.pattern_size.height; i++)
    for (int j = 0; j < board.pattern_size.width; j++)
      centers_3d.push_back({j * static_cast<float>(board.spacing_mm),
                            i * static_cast<float>(board.spacing_mm), 0});

  return centers_3d;
}

Eigen::Quaterniond read_q(const std::string & q_path)
{
  std::ifstream q_file(q_path);
  double w, x, y, z;
  q_file >> w >> x >> y >> z;
  return {w, x, y, z};
}

void load(
  const std::string & input_folder, const std::string & config_path,
  std::vector<double> & R_gimbal2imubody_data, std::vector<cv::Mat> & R_gimbal2world_list,
  std::vector<cv::Mat> & t_gimbal2world_list, std::vector<cv::Mat> & rvecs,
  std::vector<cv::Mat> & tvecs, bool interactive, bool dump_poses)
{
  // 读取yaml参数
  auto yaml = YAML::LoadFile(config_path);
  auto board = calibration::load_board_config(yaml);
  R_gimbal2imubody_data = yaml["R_gimbal2imubody"].as<std::vector<double>>();
  auto camera_matrix_data = yaml["camera_matrix"].as<std::vector<double>>();
  auto distort_coeffs_data = yaml["distort_coeffs"].as<std::vector<double>>();

  Eigen::Matrix<double, 3, 3, Eigen::RowMajor> R_gimbal2imubody(R_gimbal2imubody_data.data());
  cv::Matx33d camera_matrix(camera_matrix_data.data());
  cv::Mat distort_coeffs(distort_coeffs_data);

  // 平面标定板 PnP 存在双解，用上一帧姿态做连续性约束，避免 180° 翻转
  cv::Mat prev_rvec, prev_tvec;
  bool has_prev = false;
  std::vector<cv::Point2f> prev_centers;

  for (int i = 1; true; i++) {
    // 读取图片和对应四元数
    auto img_path = fmt::format("{}/{}.jpg", input_folder, i);
    auto q_path = fmt::format("{}/{}.txt", input_folder, i);
    auto img = cv::imread(img_path);
    Eigen::Quaterniond q = read_q(q_path);
    if (img.empty()) break;

    // 计算云台的欧拉角
    Eigen::Matrix3d R_imubody2imuabs = q.toRotationMatrix();
    Eigen::Matrix3d R_gimbal2world =
      R_gimbal2imubody.transpose() * R_imubody2imuabs * R_gimbal2imubody;
    Eigen::Vector3d ypr = tools::eulers(R_gimbal2world, 2, 1, 0) * 57.3;  // degree

    // 在图片上显示云台的欧拉角，用来检验R_gimbal2imubody是否正确
    auto drawing = img.clone();
    tools::draw_text(drawing, fmt::format("yaw   {:.2f}", ypr[0]), {40, 40}, {0, 0, 255});
    tools::draw_text(drawing, fmt::format("pitch {:.2f}", ypr[1]), {40, 80}, {0, 0, 255});
    tools::draw_text(drawing, fmt::format("roll  {:.2f}", ypr[2]), {40, 120}, {0, 0, 255});

    // 识别标定板
    std::vector<cv::Point2f> centers_2d;
    auto success = calibration::detect_board(img, board, centers_2d);

    // 棋盘格对称性会导致检测角点顺序随机翻转 180°，按上一帧顺序统一
    if (success && !prev_centers.empty() && centers_2d.size() == prev_centers.size()) {
      double d_same = 0.0, d_rev = 0.0;
      for (size_t k = 0; k < centers_2d.size(); ++k) {
        d_same += cv::norm(centers_2d[k] - prev_centers[k]);
        d_rev += cv::norm(centers_2d[k] - prev_centers[centers_2d.size() - 1 - k]);
      }
      if (d_rev < d_same) std::reverse(centers_2d.begin(), centers_2d.end());
    }
    if (success) prev_centers = centers_2d;

    // 显示识别结果
    cv::drawChessboardCorners(drawing, board.pattern_size, centers_2d, success);
    if (interactive) {
      cv::resize(drawing, drawing, {}, 0.5, 0.5);  // 显示时缩小图片尺寸
      cv::imshow("Press any to continue", drawing);
      cv::waitKey(0);
    }

    // 输出识别结果
    fmt::print("[{}] {}\n", success ? "success" : "failure", img_path);
    if (!success) continue;

    // 计算所需的数据
    cv::Mat t_gimbal2world = (cv::Mat_<double>(3, 1) << 0, 0, 0);
    cv::Mat R_gimbal2world_cv;
    cv::eigen2cv(R_gimbal2world, R_gimbal2world_cv);
    cv::Mat rvec, tvec;
    auto centers_3d_ = centers_3d(board);
    std::vector<cv::Mat> cand_rvecs, cand_tvecs;
    std::vector<double> cand_errs;
    int n_cand = cv::solvePnPGeneric(
      centers_3d_, centers_2d, camera_matrix, distort_coeffs, cand_rvecs, cand_tvecs, false,
      cv::SOLVEPNP_IPPE, cv::noArray(), cv::noArray(), cand_errs);

    int best = -1;
    double best_score = 1e18;
    for (int k = 0; k < n_cand; ++k) {
      if (cand_tvecs[k].at<double>(2, 0) <= 0) continue;  // 标定板必须在相机前方
      double score = cand_errs.empty() ? 0.0 : cand_errs[k];
      if (has_prev) {
        cv::Mat Rc, Rp;
        cv::Rodrigues(cand_rvecs[k], Rc);
        cv::Rodrigues(prev_rvec, Rp);
        double cos_ang =
          std::max(-1.0, std::min(1.0, (cv::trace(Rp.t() * Rc)[0] - 1.0) / 2.0));
        score = std::acos(cos_ang) * 57.3;  // 角度差（度），优先连续性
      }
      if (score < best_score) {
        best_score = score;
        best = k;
      }
    }
    if (best < 0) {
      fmt::print("[failure] no valid PnP solution: {}\n", img_path);
      continue;
    }
    rvec = cand_rvecs[best].clone();
    tvec = cand_tvecs[best].clone();
    prev_rvec = rvec.clone();
    prev_tvec = tvec.clone();
    has_prev = true;

    if (dump_poses) {
      Eigen::Vector3d ypr_deg = tools::eulers(R_gimbal2world, 2, 1, 0) * 57.3;
      fmt::print(
        "POSE {} {:.9f} {:.9f} {:.9f} {:.9f} {:.9f} {:.9f} {:.4f} {:.4f} {:.4f}\n", i,
        rvec.at<double>(0, 0), rvec.at<double>(1, 0), rvec.at<double>(2, 0),
        tvec.at<double>(0, 0), tvec.at<double>(1, 0), tvec.at<double>(2, 0), ypr_deg[0],
        ypr_deg[1], ypr_deg[2]);
      fmt::print(
        "RB {} {:.9f} {:.9f} {:.9f} {:.9f} {:.9f} {:.9f} {:.9f} {:.9f} {:.9f}\n", i,
        R_gimbal2world_cv.at<double>(0, 0), R_gimbal2world_cv.at<double>(0, 1),
        R_gimbal2world_cv.at<double>(0, 2), R_gimbal2world_cv.at<double>(1, 0),
        R_gimbal2world_cv.at<double>(1, 1), R_gimbal2world_cv.at<double>(1, 2),
        R_gimbal2world_cv.at<double>(2, 0), R_gimbal2world_cv.at<double>(2, 1),
        R_gimbal2world_cv.at<double>(2, 2));
    }

    // 记录所需的数据
    R_gimbal2world_list.emplace_back(R_gimbal2world_cv);
    t_gimbal2world_list.emplace_back(t_gimbal2world);
    rvecs.emplace_back(rvec);
    tvecs.emplace_back(tvec);
  }
}

void print_yaml(
  const std::vector<double> & R_gimbal2imubody_data, const cv::Mat & R_camera2gimbal,
  const cv::Mat & t_camera2gimbal, const Eigen::Vector3d & ypr)
{
  YAML::Emitter result;
  std::vector<double> R_camera2gimbal_data(
    R_camera2gimbal.begin<double>(), R_camera2gimbal.end<double>());
  std::vector<double> t_camera2gimbal_data(
    t_camera2gimbal.begin<double>(), t_camera2gimbal.end<double>());

  result << YAML::BeginMap;
  result << YAML::Key << "R_gimbal2imubody";
  result << YAML::Value << YAML::Flow << R_gimbal2imubody_data;
  result << YAML::Newline;
  result << YAML::Newline;
  result << YAML::Comment(fmt::format(
    "相机同理想情况的偏角: yaw{:.2f} pitch{:.2f} roll{:.2f} degree", ypr[0], ypr[1], ypr[2]));
  result << YAML::Key << "R_camera2gimbal";
  result << YAML::Value << YAML::Flow << R_camera2gimbal_data;
  result << YAML::Key << "t_camera2gimbal";
  result << YAML::Value << YAML::Flow << t_camera2gimbal_data;
  result << YAML::Newline;
  result << YAML::EndMap;

  fmt::print("\n{}\n", result.c_str());
}

int main(int argc, char * argv[])
{
  // 读取命令行参数
  cv::CommandLineParser cli(argc, argv, keys);
  if (cli.has("help")) {
    cli.printMessage();
    return 0;
  }
  auto input_folder = cli.get<std::string>(0);
  auto config_path = cli.get<std::string>("config-path");
  auto interactive = !cli.get<bool>("no-wait");
  auto dump_poses = cli.get<bool>("dump-poses");

  // 从输入文件夹中加载标定所需的数据
  std::vector<double> R_gimbal2imubody_data;
  std::vector<cv::Mat> R_gimbal2world_list, t_gimbal2world_list;
  std::vector<cv::Mat> rvecs, tvecs;
  load(
    input_folder, config_path, R_gimbal2imubody_data, R_gimbal2world_list, t_gimbal2world_list,
    rvecs, tvecs, interactive, dump_poses);

  // 一致性检查：手眼标定要求标定板固定，
  // 相机与云台的相对转角（角度）应基本一致
  auto rot_angle = [](const cv::Mat & R) {
    double c = (cv::trace(R)[0] - 1.0) / 2.0;
    return std::acos(std::max(-1.0, std::min(1.0, c))) * 57.3;
  };

  std::vector<cv::Mat> R_target2cam;
  for (const auto & rvec : rvecs) {
    cv::Mat R;
    cv::Rodrigues(rvec, R);
    R_target2cam.push_back(R);
  }

  std::vector<std::vector<double>> frame_diffs(rvecs.size());
  for (size_t a = 0; a < rvecs.size(); ++a) {
    for (size_t b = a + 1; b < rvecs.size(); ++b) {
      double cam_ang = rot_angle(R_target2cam[a].t() * R_target2cam[b]);
      double gim_ang = rot_angle(R_gimbal2world_list[a].t() * R_gimbal2world_list[b]);
      double diff = std::abs(cam_ang - gim_ang);
      frame_diffs[a].push_back(diff);
      frame_diffs[b].push_back(diff);
    }
  }

  // 用每帧误差的中位数评估一致性，避免个别坏帧污染整体统计
  std::vector<double> frame_score(rvecs.size(), 0.0);
  for (size_t i = 0; i < frame_diffs.size(); ++i) {
    auto & v = frame_diffs[i];
    if (v.empty()) continue;
    std::sort(v.begin(), v.end());
    frame_score[i] = v[v.size() / 2];
  }

  // 自动剔除与其它帧严重不一致的样本（通常是板子被碰/检测异常）
  const double reject_threshold = 5.0;  // degree
  std::vector<size_t> keep;
  for (size_t i = 0; i < frame_score.size(); ++i) {
    if (frame_score[i] <= reject_threshold) keep.push_back(i);
  }
  if (keep.size() < 10) {
    fmt::print("[warn] consistent frames < 10, use all frames\n");
    keep.clear();
    for (size_t i = 0; i < frame_score.size(); ++i) keep.push_back(i);
  } else if (keep.size() < frame_score.size()) {
    fmt::print("[info] rejected {} frame(s):", frame_score.size() - keep.size());
    for (size_t i = 0; i < frame_score.size(); ++i) {
      if (frame_score[i] > reject_threshold) fmt::print(" {}", i + 1);
    }
    fmt::print("\n");
  }

  std::vector<cv::Mat> Rg, tg, Rt, tt;
  for (size_t i : keep) {
    Rg.push_back(R_gimbal2world_list[i]);
    tg.push_back(t_gimbal2world_list[i]);
    Rt.push_back(R_target2cam[i]);
    tt.push_back(tvecs[i]);
  }

  double max_diff = 0.0, sum_diff = 0.0;
  int cnt = 0;
  for (size_t a = 0; a < keep.size(); ++a) {
    for (size_t b = a + 1; b < keep.size(); ++b) {
      double cam_ang = rot_angle(Rt[a].t() * Rt[b]);
      double gim_ang = rot_angle(Rg[a].t() * Rg[b]);
      double diff = std::abs(cam_ang - gim_ang);
      max_diff = std::max(max_diff, diff);
      sum_diff += diff;
      ++cnt;
    }
  }
  fmt::print(
    "[check] used {} frames, camera/gimbal mismatch: max {:.1f} deg, mean {:.1f} deg\n",
    keep.size(), max_diff, cnt > 0 ? sum_diff / cnt : 0.0);
  if (max_diff > 5.0) {
    fmt::print("[warn] data inconsistent: calibration board probably moved\n");
  }

  // 手眼标定（OpenCV 4.2 需要旋转矩阵，不能直接传 rvec）
  cv::Mat R_camera2gimbal, t_camera2gimbal;
  cv::calibrateHandEye(Rg, tg, Rt, tt, R_camera2gimbal, t_camera2gimbal);
  t_camera2gimbal /= 1e3;  // mm to m

  // 计算相机同理想情况的偏角
  Eigen::Matrix3d R_camera2gimbal_eigen;
  cv::cv2eigen(R_camera2gimbal, R_camera2gimbal_eigen);
  Eigen::Matrix3d R_gimbal2ideal{{0, -1, 0}, {0, 0, -1}, {1, 0, 0}};
  Eigen::Matrix3d R_camera2ideal = R_gimbal2ideal * R_camera2gimbal_eigen;
  Eigen::Vector3d ypr = tools::eulers(R_camera2ideal, 1, 0, 2) * 57.3;  // degree

  // 输出yaml
  print_yaml(R_gimbal2imubody_data, R_camera2gimbal, t_camera2gimbal, ypr);
}
