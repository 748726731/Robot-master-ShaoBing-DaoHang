#include <memory>

#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>

#include "geometry_msgs/msg/pose_stamped.hpp"
#include "geometry_msgs/msg/pose_with_covariance_stamped.hpp"
#include "pluginlib/class_list_macros.hpp"
#include "rclcpp/rclcpp.hpp"
#include "rviz_common/display_context.hpp"
#include "rviz_common/panel.hpp"
#include "rviz_common/ros_integration/ros_node_abstraction_iface.hpp"
#include "tf2/LinearMath/Quaternion.hpp"

namespace shao_bing_rviz_pose
{

class InitialPosePanel : public rviz_common::Panel
{
  Q_OBJECT

public:
  explicit InitialPosePanel(QWidget * parent = nullptr)
  : rviz_common::Panel(parent),
    x_(new QDoubleSpinBox(this)),
    y_(new QDoubleSpinBox(this)),
    z_(new QDoubleSpinBox(this)),
    roll_(new QDoubleSpinBox(this)),
    pitch_(new QDoubleSpinBox(this)),
    yaw_(new QDoubleSpinBox(this)),
    status_(new QLabel(this))
  {
    auto * position = new QFormLayout;
    position->addRow(tr("X (m)"), x_);
    position->addRow(tr("Y (m)"), y_);
    position->addRow(tr("Z (m)"), z_);

    auto * orientation = new QFormLayout;
    orientation->addRow(tr("Roll (rad)"), roll_);
    orientation->addRow(tr("Pitch (rad)"), pitch_);
    orientation->addRow(tr("Yaw (rad)"), yaw_);

    auto * fields = new QHBoxLayout;
    fields->addLayout(position, 1);
    fields->addLayout(orientation, 1);

    for (auto * field : {x_, y_, z_, roll_, pitch_, yaw_}) {
      field->setDecimals(4);
      field->setRange(-10000.0, 10000.0);
      field->setSingleStep(0.1);
      field->setKeyboardTracking(false);
    }
    x_->setObjectName("initial_pose_x");
    y_->setObjectName("initial_pose_y");
    z_->setObjectName("initial_pose_z");
    roll_->setObjectName("initial_pose_roll");
    pitch_->setObjectName("initial_pose_pitch");
    yaw_->setObjectName("initial_pose_yaw");

    auto * preview = new QPushButton(tr("预览 3D 位姿"), this);
    preview->setObjectName("preview_numeric_pose");
    connect(preview, &QPushButton::clicked, this, &InitialPosePanel::previewPose);
    auto * apply = new QPushButton(tr("设置初始位姿"), this);
    apply->setObjectName("apply_initial_pose");
    connect(apply, &QPushButton::clicked, this, &InitialPosePanel::publishPose);
    auto * buttons = new QHBoxLayout;
    buttons->addWidget(preview);
    buttons->addWidget(apply);

    status_->setWordWrap(true);
    status_->setText(tr("AMCL 平面定位使用 X、Y、Yaw。"));

    auto * layout = new QVBoxLayout(this);
    layout->addLayout(fields);
    layout->addLayout(buttons);
    layout->addWidget(status_);
    layout->addStretch();
  }

  void onInitialize() override
  {
    const auto node = getDisplayContext()->getRosNodeAbstraction().lock();
    if (!node) {
      status_->setText(tr("RViz 的 ROS 节点尚未就绪。"));
      return;
    }
    node_ = node->get_raw_node();
    publisher_ = node_->create_publisher<PoseMessage>("initialpose", rclcpp::QoS(5));
    preview_publisher_ = node_->create_publisher<geometry_msgs::msg::PoseStamped>(
      "numeric_pose_preview", rclcpp::QoS(1).transient_local());
  }

private:
  using PoseMessage = geometry_msgs::msg::PoseWithCovarianceStamped;

  bool readPose(geometry_msgs::msg::PoseStamped & pose)
  {
    if (!node_) {
      status_->setText(tr("RViz 的 ROS 节点尚未就绪。"));
      return false;
    }

    const auto fixed_frame = getDisplayContext()->getFixedFrame();
    if (fixed_frame.isEmpty()) {
      status_->setText(tr("请先设置 RViz 的 Fixed Frame。"));
      return false;
    }

    pose.header.frame_id = fixed_frame.toStdString();
    pose.header.stamp = node_->now();
    pose.pose.position.x = x_->value();
    pose.pose.position.y = y_->value();
    pose.pose.position.z = z_->value();
    tf2::Quaternion orientation;
    orientation.setRPY(roll_->value(), pitch_->value(), yaw_->value());
    pose.pose.orientation.x = orientation.x();
    pose.pose.orientation.y = orientation.y();
    pose.pose.orientation.z = orientation.z();
    pose.pose.orientation.w = orientation.w();
    return true;
  }

  void previewPose()
  {
    geometry_msgs::msg::PoseStamped pose;
    if (!readPose(pose)) {
      return;
    }
    preview_publisher_->publish(pose);
    status_->setText(tr("已在地图上显示位姿坐标轴。"));
  }

  void publishPose()
  {
    geometry_msgs::msg::PoseStamped pose;
    if (!readPose(pose)) {
      return;
    }
    if (publisher_->get_subscription_count() == 0) {
      status_->setText(tr("未检测到定位订阅者。请确认 Nav2 已启动。"));
      return;
    }

    PoseMessage message;
    message.header = pose.header;
    message.pose.pose = pose.pose;

    // Match the default RViz 2D Pose Estimate uncertainties.
    constexpr double yaw_variance = 0.06853891909122467;
    message.pose.covariance[0] = 0.25;
    message.pose.covariance[7] = 0.25;
    message.pose.covariance[35] = yaw_variance;

    publisher_->publish(message);
    status_->setText(tr("已发送初始位姿。AMCL 使用 X、Y、Yaw。"));
  }

  QDoubleSpinBox * x_;
  QDoubleSpinBox * y_;
  QDoubleSpinBox * z_;
  QDoubleSpinBox * roll_;
  QDoubleSpinBox * pitch_;
  QDoubleSpinBox * yaw_;
  QLabel * status_;
  rclcpp::Node::SharedPtr node_;
  rclcpp::Publisher<PoseMessage>::SharedPtr publisher_;
  rclcpp::Publisher<geometry_msgs::msg::PoseStamped>::SharedPtr preview_publisher_;
};

}  // namespace shao_bing_rviz_pose

PLUGINLIB_EXPORT_CLASS(shao_bing_rviz_pose::InitialPosePanel, rviz_common::Panel)

#include "initial_pose_panel.moc"
