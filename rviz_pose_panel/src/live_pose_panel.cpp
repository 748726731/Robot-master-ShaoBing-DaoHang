#include <array>
#include <cmath>
#include <string>

#include <QFontDatabase>
#include <QGridLayout>
#include <QLabel>
#include <QTimer>
#include <QVBoxLayout>

#include "pluginlib/class_list_macros.hpp"
#include "rviz_common/display_context.hpp"
#include "rviz_common/frame_manager_iface.hpp"
#include "rviz_common/panel.hpp"
#include "tf2/LinearMath/Matrix3x3.hpp"
#include "tf2/LinearMath/Quaternion.hpp"

namespace shao_bing_rviz_pose
{

class LivePosePanel : public rviz_common::Panel
{
  Q_OBJECT

public:
  explicit LivePosePanel(QWidget * parent = nullptr)
  : rviz_common::Panel(parent), source_(new QLabel(this)), timer_(new QTimer(this))
  {
    const std::array<QString, 6> names = {
      tr("X (m)"), tr("Y (m)"), tr("Z (m)"), tr("Roll (rad)"), tr("Pitch (rad)"), tr("Yaw (rad)")
    };
    const std::array<const char *, 6> object_names = {
      "live_x", "live_y", "live_z", "live_roll", "live_pitch", "live_yaw"
    };
    const auto number_font = QFontDatabase::systemFont(QFontDatabase::FixedFont);

    auto * fields = new QGridLayout;
    for (std::size_t index = 0; index < fields_.size(); ++index) {
      const int row = index % 3;
      const int column = index < 3 ? 0 : 2;
      auto * value = new QLabel(QStringLiteral("—"), this);
      value->setFont(number_font);
      value->setObjectName(QString::fromLatin1(object_names[index]));
      value->setTextInteractionFlags(Qt::TextSelectableByMouse);
      fields_[index] = value;
      fields->addWidget(new QLabel(names[index], this), row, column);
      fields->addWidget(value, row, column + 1);
    }
    fields->setColumnStretch(1, 1);
    fields->setColumnStretch(3, 1);

    source_->setWordWrap(true);
    auto * layout = new QVBoxLayout(this);
    layout->addLayout(fields);
    layout->addWidget(source_);
    layout->addStretch();

    connect(timer_, &QTimer::timeout, this, &LivePosePanel::updatePose);
  }

  void onInitialize() override
  {
    updatePose();
    timer_->start(100);
  }

private:
  void updatePose()
  {
    static const std::string base_frame = "base_footprint";
    auto * frames = getDisplayContext()->getFrameManager();
    const auto fixed_frame = getDisplayContext()->getFixedFrame();
    const auto transform = tr("%1 → %2").arg(fixed_frame, QString::fromStdString(base_frame));
    Ogre::Vector3 position;
    Ogre::Quaternion orientation;
    if (!frames || !frames->getTransform(base_frame, position, orientation)) {
      for (auto * field : fields_) {
        field->setText(QStringLiteral("—"));
      }
      source_->setText(tr("等待 TF  %1").arg(transform));
      return;
    }

    const tf2::Quaternion rotation(orientation.x, orientation.y, orientation.z, orientation.w);
    tf2Scalar roll;
    tf2Scalar pitch;
    tf2Scalar yaw;
    tf2::Matrix3x3(rotation).getRPY(roll, pitch, yaw);
    const std::array<double, 6> values = {position.x, position.y, position.z, roll, pitch, yaw};
    for (std::size_t index = 0; index < values.size(); ++index) {
      const double rounded_zero = std::abs(values[index]) < 0.00005 ? 0.0 : values[index];
      fields_[index]->setText(QString::number(rounded_zero, 'f', 4));
    }
    source_->setText(tr("TF  %1").arg(transform));
  }

  QLabel * source_;
  QTimer * timer_;
  std::array<QLabel *, 6> fields_;
};

}  // namespace shao_bing_rviz_pose

PLUGINLIB_EXPORT_CLASS(shao_bing_rviz_pose::LivePosePanel, rviz_common::Panel)

#include "live_pose_panel.moc"
