# sp_vision_25 NUC 迁移交接文档

> 适用场景：RoboMaster 1V1 / 3V3 步兵纯自瞄移植
>
> 当前整理日期：2026-10-28
>
> 原始项目：TongjiSuperPower/sp_vision_25

## 1. 交接目标

本文档用于把当前虚拟机中的复现状态交接给下一位开发者，并指导把工程迁移到目标 NUC。

最终目标是形成以下完整链路：

```text
海康 USB3 相机
→ YOLO 装甲板检测
→ PnP 位姿解算
→ 整车 EKF
→ 瞄准/开火决策
→ C 板 CAN 通信
→ 云台与发射机构
```

当前工程只维护自瞄相关功能。打符、全向感知、哨兵和无人机不是目标功能。

## 2. 已完成状态

已在当前 VMware 虚拟机中完成：

- Ubuntu 22.04.5 环境下完整依赖安装。
- OpenVINO 2024.6.0 安装和 CPU 推理验证。
- 海康完整 MVS 5.1.0 SDK 安装。
- 完整工程 CMake 配置和编译。
- 33 个可执行程序生成。
- 620 帧离线自瞄回放。
- YOLO、Tracker、Aimer 和 Planner 的离线运行。
- 海康 MV-CU013-A0UC USB3 实时取图。
- 实时 YOLO 检测。
- 纯相机实时重投影调试。

当前尚未完成：

- 当前相机的内参标定。
- 当前相机与云台的手眼标定。
- C 板真实 IMU/CAN 联调。
- 云台闭环控制和实车命中率验证。
- 3V3 多目标优先级和切换策略。
- NUC 上的 GPU 推理与性能验证。

## 3. 当前硬件和环境

### 3.1 虚拟机环境

| 项目 | 当前值 |
|---|---|
| 系统 | Ubuntu 22.04.5 LTS |
| 架构 | x86_64 |
| CPU | 宿主 i7-14700KF，虚拟机 12 vCPU |
| 内存 | 约 11 GiB |
| 虚拟化 | VMware |
| GPU | VMware SVGA，无 Intel GPU |
| USB 控制器 | VMware USB 3.1 |

### 3.2 相机

当前实测相机：

```text
Hikrobot MV-CU013-A0UC
VID:PID = 2bdf:0001
```

原项目参考相机是：

```text
Hikrobot MV-CS016-10UC
```

两者的内参、分辨率和视野不能默认共用。

当前相机已通过 USB3 连接：

```text
speed   = 5000 Mbps
version = 3.20
```

实测采集帧率约：

```text
120 FPS
```

USB2 状态下约为 28.5 FPS。若 NUC 上再次出现低帧率，应首先检查：

```bash
lsusb -t
for d in /sys/bus/usb/devices/*; do
  if [ "$(cat "$d/idVendor" 2>/dev/null)" = "2bdf" ]; then
    echo "$d"
    cat "$d/speed" "$d/version"
  fi
done
```

正常应显示 `5000` 和 `3.00` 或以上。

### 3.3 软件版本

| 软件 | 版本 |
|---|---|
| CMake | 3.22.1 |
| OpenCV | 4.5.4 |
| Eigen | 3.4.0 |
| fmt | 8.1.1 |
| spdlog | 1.9.2 |
| yaml-cpp | 0.7.0 |
| nlohmann-json | 3.10.5 |
| Ceres | 2.0.0 |
| OpenVINO | 2024.6.0 |
| 海康 MVS | 5.1.0 |
| 海康相机 SDK | 4.8.2.1 |
| 海康 USB3 传输层 | 4.8.0.2 |

安装路径：

```text
/opt/intel/openvino_2024.6.0
/opt/MVS
```

## 4. 一键环境恢复

仓库新增了：

```text
scripts/bootstrap_ubuntu22.sh
```

在 NUC 上执行：

```bash
cd ~/sp_vision_25
sudo bash scripts/bootstrap_ubuntu22.sh
```

脚本会完成：

- 安装 CMake、OpenCV、Eigen、fmt、spdlog、yaml-cpp、json、usb、Ceres 等 apt 依赖。
- 安装 OpenVINO 2024.6.0 到项目硬编码路径。
- 下载并校验海康 MVS 5.1.0 Linux x86_64 官方包。
- 安装完整海康 SDK。
- 安装海康 USB 设备 udev 规则。
- 创建 `/etc/profile.d/openvino.sh`。
- 创建 `/etc/profile.d/mvs.sh`。

脚本为幂等脚本。已安装的依赖和 SDK 不会重复安装，但首次运行需要 root、网络和足够磁盘空间。

### 4.1 无网络 NUC 的离线迁移

首次安装涉及：

```text
OpenVINO 约 52 MiB
MVS 官方 ZIP 约 368 MiB
```

如果 NUC 无法联网，可以一起复制：

```text
/var/cache/sp_vision
/tmp/l_openvino_toolkit_ubuntu22_2024.6.0.17404.4c0f47d2335_x86_64.tgz
/tmp/MVS-5.1.0_Linux_x86_64_20260909.zip
```

脚本会优先使用本地缓存。

### 4.2 当前终端启用环境

新开登录终端通常会自动加载，但非登录终端应显式执行：

```bash
source /etc/profile.d/openvino.sh
source /etc/profile.d/mvs.sh
```

### 4.3 海康权限

udev 规则：

```udev
SUBSYSTEM=="usb", ATTR{idVendor}=="2bdf", MODE="0660", GROUP="plugdev"
```

当前用户应属于 `plugdev`：

```bash
groups
```

如果刚加入用户组，需要注销后重新登录。

## 5. 编译与基础验证

### 5.1 编译

```bash
source /etc/profile.d/openvino.sh
source /etc/profile.d/mvs.sh

cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j8
```

当前编译应生成 33 个程序。

检查动态库：

```bash
ldd build/camera_test | grep -E 'MvCamera|MvUsb'
```

预期海康库来自：

```text
/opt/MVS/lib/64/libMvCameraControl.so
```

`libMvUsb3vTL.so` 是运行时动态加载，因此不一定会出现在 `ldd` 结果中。确认文件存在：

```bash
ls -l /opt/MVS/lib/64/libMvUsb3vTL.so
```

### 5.2 离线回放

```bash
./build/auto_aim_test
```

当前 demo 存在一个已知数据问题：

```text
demo.avi：686 帧
demo.txt：620 帧
```

建议只跑对齐部分：

```bash
./build/auto_aim_test --end-index=619
```

虚拟机基线性能：

```text
YOLO 平均约 9.2 ms，P95 约 10.9 ms
Tracker 平均约 0.21 ms
Aimer 平均约 0.1 ms 以内
```

### 5.3 规划器离线测试

```bash
./build/planner_test_offline configs/demo.yaml
```

按 `Ctrl+C` 退出。

## 6. 相机使用

### 6.1 单纯取图

注意 `camera_test` 的参数必须使用等号形式：

```bash
./build/camera_test --config-path=configs/demo.yaml --display
```

以下形式不能正确绑定配置路径：

```bash
# 不要这样使用
./build/camera_test -c configs/demo.yaml -d
```

### 6.2 实时检测

```bash
./build/camera_detect_test configs/demo.yaml
```

只显示 `detection` 窗口，不执行 PnP、Tracker 或重投影。

### 6.3 纯相机重投影调试

```bash
./build/camera_reproject_test configs/demo.yaml
```

颜色定义：

| 颜色 | 含义 |
|---|---|
| 黄色 | YOLO 原始四角点 |
| 绿色 | EKF 估计装甲板重新投影 |
| 红色 | Aimer 预测瞄准点 |

该程序为了在无 C 板时运行，使用固定单位姿态：

```text
R_gimbal2world = I
```

因此该模式只能检查视觉链路，不能作为真实自瞄结果。

### 6.4 用手机图片测试的限制

手机屏幕、缩放打印图不能用于验证 EKF。

原因是 Solver 固定假设：

```text
小装甲板宽度：135 mm
大装甲板宽度：230 mm
灯条长度：56 mm
```

如果图案尺寸不是真实尺寸，或者手机只做平面移动，EKF 会得到异常半径并输出：

```text
[Target] r=...
[Tracker] Target diverged!
```

手机图片只适合验证 `detection` 窗口中的 YOLO 检测。

## 7. 相机标定

### 7.1 纯相机内参采集

`capture_calib` 是不依赖 CBoard/IMU 的内参采集程序，适用于棋盘格或对称圆点板。

棋盘格配置示例：

```yaml
board_type: chessboard
pattern_cols: 9
pattern_rows: 6
square_size_mm: 25.0
```

`pattern_cols/pattern_rows` 表示内角点数量，不是棋盘方块数量。

执行：

```bash
./build/capture_calib \
  configs/calibration_chessboard.yaml \
  --output-folder=assets/calib_chessboard
```

按 `s` 只保存成功识别标定板的图片，按 `q` 退出。窗口中同时显示实际图像分辨率。

现有 `capture` 仍用于手眼标定，因为它会同时保存图片和对应 IMU 四元数。

### 7.2 标定板类型

`calibrate_camera` 现在根据 YAML 的 `board_type` 选择棋盘格或圆点板。

棋盘格：

```yaml
board_type: chessboard
pattern_cols: 9
pattern_rows: 6
square_size_mm: 25.0
```

对称圆点板：

```yaml
board_type: circles
pattern_cols: 10
pattern_rows: 7
center_distance_mm: 40
```

`.yaml` 数值必须与实际标定板一致。

### 7.3 内参采集要求

建议采集 25–40 张有效图片：

- 标定板占画面约 1/3 到 1/2。
- 覆盖画面中心、四角和边缘。
- 包含不同距离和适度倾斜。
- 图像清晰，无运动模糊。
- 相机分辨率、曝光、增益和焦距固定。
- 标定时使用最终上车分辨率。

### 7.4 内参计算

准备好 `1.jpg`、`2.jpg` 等图片后：

```bash
./build/calibrate_camera \
  assets/calib_chessboard \
  --config-path=configs/calibration_chessboard.yaml
```

程序输出：

```yaml
camera_matrix: [...]
distort_coeffs: [...]
```

要求重投影误差尽量达到约 0.3 px 或更好。

### 7.5 手眼标定

手眼标定需要：

```text
相机
+ 固定标定板
+ 云台转动机构
+ 与图片时间对齐的 IMU 四元数
+ C 板或等效姿态数据源
```

不要求装在完整整车上，但要求使用最终相机、镜头、安装支架和坐标系。

执行：

```bash
./build/calibrate_handeye assets/img_with_q --config-path=configs/calibration.yaml
```

输出：

```yaml
R_camera2gimbal
t_camera2gimbal
R_gimbal2imubody
```

相机、镜头或安装位置发生任何变化后，必须重新标定。

## 8. 新建机器人配置

不要继续覆盖 `configs/demo.yaml` 作为整车配置。建议复制一份新文件，例如：

```bash
cp configs/standard4.yaml configs/infantry.yaml
```

至少修改：

- `enemy_color`
- `camera_name`
- `exposure_ms`
- `gain`
- `vid_pid`
- `device`
- `camera_matrix`
- `distort_coeffs`
- `R_camera2gimbal`
- `t_camera2gimbal`
- `R_gimbal2imubody`
- CAN ID
- `can_interface`
- `com_port`（仅串口方案）
- 跟踪、瞄准和发火参数
- Planner 最大加速度

首次在 NUC 上运行建议使用：

```yaml
device: CPU
```

确认链路后再测试：

```yaml
device: GPU
```

NUC 原项目使用的 i7-1260P 具备 Intel Iris Xe 核显，可通过 OpenVINO GPU 插件推理。

## 9. C 板与下位机

### 9.1 CAN 方案

`io::CBoard` 使用 SocketCAN。

视觉发送 8 字节：

```text
data[0] control
data[1] shoot
data[2..3] yaw * 10000
data[4..5] pitch * 10000
data[6..7] horizon_distance * 10000
```

C 板上行帧包含：

```text
图像时刻对应的 IMU 四元数
弹速
模式
射击模式
```

检查：

```bash
ip -details link show can0
./build/cboard_test configs/infantry.yaml
```

C 板构造函数会等待 IMU 四元数；没有下位机时阻塞属于预期行为。

### 9.2 串口/Planner 方案

`io::Gimbal` 使用串口和 CRC16，向下位机发送：

```text
yaw, yaw_vel, yaw_acc
pitch, pitch_vel, pitch_acc
```

这要求下位机实现计算力矩控制或等效三阶前馈控制。

需要检查：

- 串口设备名（`/dev/gimbal`）。
- 串口波特率：已在 `Gimbal` 构造函数中读取 YAML 的 `baud_rate`（默认 115200）并调用
  `setBaudrate()`；必须与下位机固件一致。
- 双端结构体布局。
- CRC16。
- 下位机控制频率。

## 10. 上车验证顺序

严格按以下顺序执行，不要直接运行完整自瞄：

```text
1. camera_test           相机取图、帧率和曝光
2. cboard_test           IMU、模式、弹速
3. gimbal_test           云台串口协议（仅串口方案）
4. camera_detect_test    实时装甲板识别
5. capture + calibrate_camera
6. calibrate_handeye
7. camera_reproject_test 检查二维检测、PnP 和重投影
8. minimum_vision_system
9. planner_test_offline
10. planner_test         实车云台响应
11. standard_mpc 或精简后的步兵主程序
```

## 11. 主程序选择

### 11.1 推荐起步

如果电控兼容 C 板 CAN 协议，以 `mt_standard.cpp` 为基础裁剪：

```text
异步 YOLO 推理
主线程 Tracker/EKF
CommandGener 约 500 Hz 输出
```

需要移除打符分支和 `auto_buff` 依赖。

### 11.2 Planner 路线

如果电控支持位置、速度、加速度和计算力矩控制，使用 `standard_mpc.cpp` 为基础：

```text
TinyMPC 生成 100 点规划轨迹
plan 线程约 100 Hz
Gimbal 串口发送三阶前馈
```

### 11.3 不建议直接使用

`src/standard.cpp` 虽然流程最短，但存在两个限制：

- 创建了 Shooter 却没有调用。
- 没有根据自瞄/打符/空闲模式分支。

因此它只适合作为理解代码的最小示例，不应直接作为生产主程序。

## 12. 已知代码风险与注意事项

### 12.1 Aimer 小陀螺判断疑似错误

位置：

```text
tasks/auto_aim/aimer.cpp
```

当前条件：

```cpp
if (std::abs(target.ekf_x()[8]) <= 2 && target.name != ArmorName::outpost)
```

EKF 状态中：

```text
[7] = 角速度 w
[8] = 半径 r
```

这里疑似应使用 `[7]`。半径通常始终小于 2，可能导致高速小陀螺分支不可达。

上车前必须建立单元测试或离线录包验证。

### 12.2 Tracker 图像中心（已修复）

原代码硬编码 `(1440/2, 1080/2)`。现已改为在 `Tracker` 构造时从相机内参读取 `cx/cy`：

```cpp
img_center_{solver.camera_matrix().at<double>(0, 2),
            solver.camera_matrix().at<double>(1, 2)}
```

本机标定下为 `(755.1, 491.4)`。更换相机或重标内参后该中心自动跟随，无需改代码。

### 12.3 EKF 卡方检验需核验

当前代码对 4 维残差使用：

```text
NIS threshold = 0.711
NEES threshold = 0.711
```

标准四自由度 95% 卡方阈值约为 9.49。当前阈值和“更新后残差/后验协方差”的统计口径需要重新验证，否则可能出现过早重置。

### 12.4 普通步兵目标优先级未初始化

`Armor::priority` 在普通 YOLO 路径中没有明确赋值，但 Tracker 会按优先级排序。

3V3 中必须定义明确的多目标策略，例如：

```text
可击杀目标
→ 威胁等级
→ 图像中心距离
→ 目标距离
```

不能依赖未初始化字段或只保留当前锁定目标。

### 12.5 海康驱动只选择第一台相机

当前代码枚举 USB 设备后直接使用：

```cpp
device_list.pDeviceInfo[0]
```

连接多台海康相机时必须按序列号或 VID/PID 选择，否则可能打开错误设备。

### 12.6 像素格式限制

当前驱动明确支持：

```text
BayerGR8
BayerRG8
BayerGB8
BayerBG8
```

更换相机型号后应检查实际像素格式。

### 12.7 弹道和自车运动

当前弹道模型不考虑空气阻力。

当前自瞄没有使用轮式里程计，无法正确处理边跑边打。该限制来自原作者 README，不是当前环境问题。

### 12.8 demo 数据长度不一致

`demo.avi` 比 `demo.txt` 多约 66 帧。完整回放尾部的时间戳和四元数不可靠。

### 12.9 工作区存在大量换行差异

当前大量 tracked 文件显示为 modified，但忽略行尾后主要语义改动只有：

```text
CMakeLists.txt
io/CMakeLists.txt
tasks/auto_aim/target.hpp
```

检查真实改动：

```bash
git diff --ignore-space-at-eol
```

不要在不了解来源的情况下把全部 CRLF 差异一次性提交。

## 13. 当前新增文件

| 文件 | 作用 |
|---|---|
| `scripts/bootstrap_ubuntu22.sh` | 安装 apt 依赖、OpenVINO、MVS、udev |
| `calibration/capture_calib.cpp` | 不依赖 CBoard 的棋盘格/圆点板内参采集 |
| `calibration/board_detection.hpp` | 棋盘格与圆点板检测及三维角点生成 |
| `configs/calibration_chessboard.yaml` | 棋盘格内参标定配置模板 |
| `tests/camera_reproject_test.cpp` | 纯相机实时检测与重投影调试 |
| `NUC迁移交接文档.md` | 当前交接说明 |

`io/CMakeLists.txt` 已改为优先链接：

```text
/opt/MVS/lib/64/libMvCameraControl.so
```

`CMakeLists.txt` 已加入 `camera_reproject_test`。

## 14. NUC 迁移完成标准

只有满足以下条件才算完成迁移：

- NUC 原生 Ubuntu 可以直接编译。
- 相机稳定运行在 USB3。
- 能实时显示 `detection`。
- 当前相机内参标定完成，重投影误差达到可接受范围。
- 使用真实装甲板时 `reprojection` 不再频繁发散。
- C 板四元数、弹速和模式读取正常。
- 云台能够响应最终 yaw/pitch 指令。
- Planner 的加速度限制与真实云台能力一致。
- 3V3 多目标规则明确且可重复。
- 完整链路连续运行至少 30 分钟无崩溃、无持续掉线。
- 有机器人专用的独立 YAML，不依赖 `demo.yaml`。

## 15. 接手后建议的第一天工作

1. 在 NUC 上执行环境脚本并完整编译。
2. 用 `camera_test` 确认 USB3 和约 120 FPS。
3. 用 `camera_detect_test` 确认 YOLO。
4. 确认相机实际分辨率和像素格式。
5. 准备真实尺寸装甲板和标定板。
6. 新建机器人专用 YAML。
7. 开始相机内参标定。
8. 不要在上车标定完成前根据 `reprojection` 调 Tracker 发散阈值。

## 16. 本机（NUC13ANKi5，Ubuntu 20.04.6）迁移结果（2026-10-28）

目标机实际为 **Ubuntu 20.04.6 LTS（16 vCPU，内存 7.3 GiB）**，不能直接套用本文档第 3 节的 22.04 结论，已完成以下适配。

### 16.1 环境

- OpenVINO 2024.6.0：必须使用 ubuntu20 包
  `l_openvino_toolkit_ubuntu20_2024.6.0.17404.4c0f47d2335_x86_64.tgz`
- 海康 MVS 5.1.0：安装于 `/opt/MVS`，udev 规则已配置
- 内核：mainline **6.8.12-060812-generic**（原 5.15 的 i915 不支持 i5-1340P 核显）
  - 补装了 `adlp_dmc_ver2_16.bin`、`adlp_guc_70.bin` 固件
  - 旧内核 5.15.0-139 保留，GRUB 超时 5s 可回退
- 系统依赖版本过旧，已升级（均装到 `/usr/local`）：
  - Eigen 3.3.7 → 3.4.0
  - fmt 6.1.2 → 8.1.1
  - spdlog 1.5.0 → 1.9.2（external fmt）
  - OpenCV 保持 4.2.0；Ceres 未被使用，不升级

### 16.2 编译适配（必需）

| 文件 | 修改 |
|---|---|
| `CMakeLists.txt` | 增加 `SPDLOG_FMT_EXTERNAL`；OpenCV < 4.3 时跳过 `calibrate_robotworld_handeye`；OpenVINO/TBB 写入 RPATH（`--disable-new-dtags`，保证 libopenvino→libtbb 间接依赖可解析） |
| `tools/CMakeLists.txt` | `tools` 公开链接 `Threads::Threads`（recorder 使用 std::thread） |
| `tracker.cpp` / `detector.cpp` / `ransac_sine_fitter.cpp` | 补 `#include <numeric>`（GCC 9 不再隐式包含） |
| `tasks/auto_buff/buff_aimer.cpp` | `fsqrt` → `std::sqrt`，补 `<cmath>` |
| `autostart.sh` / `watchdog.sh` | 自启改用脚本自身目录；watchdog 显式加载 profile.d |

### 16.3 编译（必须限制并行度）

本机内存仅 7.3G，全核 `make -j16` 会 OOM 并把系统卡死（已实际发生）。统一使用：

```bash
bash scripts/build.sh    # 内部 make -j2
```

### 16.4 已验证

- 33 个可执行文件全部构建成功
- **核显已启用**：i915 绑定 + GuC/HuC 固件加载成功，OpenVINO GPU 推理约 **11–15 ms/帧**，
  `configs/` 下全部 YAML 已统一为 `device: GPU`
  （注意：`AUTO` / `AUTO:GPU,CPU` 在本机实测仍会选 CPU，约 30 ms，不能替代显式 GPU）
- `auto_aim_test` 离线流水线正常（CPU 推理约 25–50 ms/帧）
- `planner_test_offline configs/demo.yaml` 正常运行（实时循环，Ctrl+C 退出）
- 二进制已带 RPATH，不 source 环境脚本也可启动
- 尚未连接相机：内参/手眼标定、C 板联调仍待完成

### 16.5 剩余工作

按第 15 节执行，重点是：接相机 → 内参标定 → 手眼标定 → C 板联调 → 机器人专用 YAML → 实车调参。

