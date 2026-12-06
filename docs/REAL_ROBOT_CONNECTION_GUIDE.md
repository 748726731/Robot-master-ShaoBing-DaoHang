# 哨兵实车接入指南与现场采集清单

仿真的单点导航、绕障和多点导航已由操作者完成。现在进入 [节点 2｜实车接口](PROJECT_ROADMAP.md#按六个节点推进)。第一次到车边的任务是**让你的电脑登录车载小主机，确认它正在跑什么，拿到真实雷达和底盘接口的线索**。这一趟可以让车全程静止。

**12 月 5 日现场更新**　操作者确认车载机是 Jetson Orin Nano Super，已给车上电。此前旧主机名未解析、旧 SSH 路径超时，现场也暂时接不上屏幕和键盘。先向原部署人员拿到这台 Jetson 的现用登录方式，原有雷达及串口线保持原接法。进入终端后，用第 3 节核对真实系统、JetPack/ROS 环境和已有启动项。[当晚复盘](../12.5/当天详细复盘.md#夜间第一次到实车边卡在进入主机)

## 1. 到车边先做这五件事

1. 带上笔记本、显示器和小主机适用的显示线、USB 键盘。能接入队内现有网络就带网线。有 U 盘也可以带上，SSH 暂时用不了时可以拷资料。
2. 用队里现有的静止调试方式给小主机和雷达上电，保持底盘禁止运动，现场的人能随时停止供电或使用车上已有的急停。先拍小主机接口、雷达铭牌、雷达线两端和小主机到控制板的接线。
3. 在小主机上确认用户名和 IP，从笔记本用 SSH 登进去。没有网络时直接用显示器和键盘，照样可以完成采集。
4. 在**小主机的终端**跑第 3 节的采集命令。如果已有雷达数据，再跑第 4 节，挪动纸箱看扫描变化。
5. 把第 6 节的清单和现场记录带回。当天能先拿到**系统版本、雷达型号和接线、正在使用的项目路径和配置**，就足够安排下一步。

SSH 连通只说明你的笔记本能操作车载 Linux。雷达是否有数据、STM32 能不能回传运动数据、底盘能不能接收速度，是这之后要分别核实的三件事。

## 2. 怎么连车载小主机

### 有队内网络或可以接屏幕

1. 笔记本和小主机接入同一个允许设备互访的队内网络。小主机原本已经接了雷达网线时，保留这条线，优先用小主机的 Wi-Fi 或另一个确认空闲的网口连接笔记本。
2. 如果手边已有队里确认的登录地址，直接试第 4 步。如果没有，在小主机接屏幕和键盘，登录后按 `Ctrl+Alt+T` 打开终端，查看账号和网口。

   ```bash
   whoami
   hostname
   ip -br -4 addr
   ip -4 route
   ```

3. `whoami` 的结果是车上的登录用户。`ip -br -4 addr` 里选**连接笔记本所在网络**的接口地址。例如 `wlp2s0 UP 192.168.1.42/24` 里用 `192.168.1.42`。`lo` 的 `127.0.0.1` 是小主机自己的回环地址。若已知小主机接入队里的路由器，也可以从路由器的 DHCP 客户端列表查它的地址。
4. 在**你自己的笔记本**开终端运行下面命令，把示例账号和 IP 替换成刚查到的值。默认 SSH 端口通常为 22，队里若用了其他端口，用 `ssh -p 端口 用户名@车载IP`。

   ```bash
   ssh -o ConnectTimeout=5 caruser@192.168.1.42
   ```

5. 第一次连接提示确认主机指纹时，请和现场小主机核对。若提示的算法是 ED25519，可以在小主机本地执行 `ssh-keygen -lf /etc/ssh/ssh_host_ed25519_key.pub` 比对。登录密码由你在终端输入，输入时屏幕通常无回显。进去后执行 `hostname` 和 `whoami`，与小主机屏幕上的结果一致就连上了。输入 `exit` 退出 SSH。[Ubuntu OpenSSH 文档](https://ubuntu.com/server/docs/how-to/security/openssh-server/)

| 笔记本显示的结果 | 现场怎么处理 |
| --- | --- |
| `Connection timed out` 或 `No route to host` | 回小主机屏幕重新看 IP，确认地址属于与笔记本互通的接口。检查是否用了访客 Wi-Fi、热点的设备隔离，或者误选了雷达专用网口地址。 |
| `Connection refused` | 在小主机本地执行 `systemctl status ssh.service ssh.socket --no-pager` 和 `ss -ltn`，确认 SSH 是否正在监听，以及端口是多少。 |
| `Permission denied` | 核对车上的账号和队里允许的登录方式。找设备管理员确认当前密码或已配置的公钥，期间可从本地屏幕继续采集。 |
| `REMOTE HOST IDENTIFICATION HAS CHANGED` | 到车旁核对当前地址、设备指纹，以及小主机是否换机或重装。确认设备身份后再处理这台机器的旧记录。 |

Ubuntu 上如果确实没装 SSH 服务，而且你有这台机器的管理权限、有可用软件源，可以在小主机屏幕上安装 `sudo apt install openssh-server`，然后用上面的命令检查监听。若现场没网或暂时不动系统，接屏幕采集后用 U 盘带回即可。[Ubuntu OpenSSH 安装说明](https://ubuntu.com/server/docs/how-to/security/openssh-server/#install-openssh)

### 没有可用 Wi-Fi，只有网线

最省事的是把笔记本和小主机的**空闲网口**接到一台有 DHCP 的小路由器，再从小主机屏幕查 IP。只有一根线直连时，两端如果都能设置临时 IPv4，可以选一段与雷达和已有网络都不冲突的地址。例如笔记本 `192.168.77.1/24`，小主机 `192.168.77.2/24`，这条临时连接的网关和 DNS 留空。然后从笔记本 SSH 到 `192.168.77.2`。记录原设置，测试完恢复。小主机只有一个已连接雷达的网口时，优先改走 Wi-Fi、兼容的 USB 网卡，或直接接屏幕。

## 3. 连上之后先采集系统、设备和运行状态

下面这组在**车载小主机**上执行，走 SSH 和接屏幕都一样。可以逐行复制，也可以一次粘贴整段。把输出存成 `01-系统和接口.txt`，或者截关键结果。USB 命令没装、设备没出现在列表里、ROS 路径没找到等现象也记下来。

```bash
date -Is
hostname
whoami
cat /etc/os-release
uname -r
uname -m
cat /sys/class/dmi/id/product_name 2>/dev/null
lscpu | head -18
free -h
df -h / "$HOME"

ip -br link
ip -br -4 addr
ip -4 route
ip -details link show type can
lsusb
lsusb -t
for device in /dev/serial/by-id/* /dev/serial/by-path/* /dev/ttyUSB* /dev/ttyACM* /dev/gimbal; do
  if [ -e "$device" ] || [ -L "$device" ]; then ls -ld "$device"; fi
done

command -v ros2 || true
command -v rostopic || true
if [ -d /opt/ros ]; then ls -1 /opt/ros; fi
printenv ROS_VERSION ROS_DISTRO ROS_DOMAIN_ID RMW_IMPLEMENTATION ROS_LOCALHOST_ONLY ROS_AUTOMATIC_DISCOVERY_RANGE || true
python3 --version
if command -v dpkg-query >/dev/null; then
  dpkg-query -W nvidia-l4t-core nvidia-jetpack 2>/dev/null || true
fi
```

**有显示器时顺手确认谁在运行。** 查看桌面有没有雷达程序、终端或旧的启动快捷方式。下面几条在小主机上列出服务和进程名，用来找设备相关的条目，通常留与项目有关的几行就够了。

```bash
systemctl list-units --type=service --state=running --no-pager
systemctl --user list-units --type=service --state=running --no-pager
ps -eo pid,comm
```

找到相关服务后，记录它的 `WorkingDirectory`、`ExecStart`、`FragmentPath` 和是否正在运行。例如把变量换成实际服务名，再执行下面的命令。用户服务要在 `systemctl` 后加 `--user`。若靠桌面自启、`screen`、Docker 或手开终端启动，记下对应的入口和当前使用的配置路径。可执行文件位置和启动时传入的 YAML 比「家目录有个同名工程」更能说明当前到底运行哪一份。

```bash
unit='实际服务名.service'
systemctl show "$unit" -p ActiveState -p FragmentPath -p User -p WorkingDirectory -p ExecStart
```

普通 SSH 环境可能和车上运行程序的环境不同。`ROS_DISTRO` 空着或找不到 `ros2` 时，继续核对 `/opt/ros`、车上已有工作区，以及实际服务是否在容器内运行。仓库里的旧 NUC 记录是 Ubuntu 20.04.6，仿真机用 ROS 2 Lyrical。**以这台车本次查到的系统、ROS 和驱动为准，再定部署版本。** [旧 NUC 环境记录](../sources/sp_vision_25/NUC迁移交接文档.md#16-本机nuc13anki5ubuntu-20046迁移结果2026-10-28) · [ROS 2 目标平台说明](https://raw.githubusercontent.com/ros-infrastructure/rep/master/rep-2000.rst)

## 4. 看真雷达和反馈有没有数据

先认铭牌，再看线的两端。**360° 是视野描述**，型号、硬件接口和驱动输出靠现场检查。拍清雷达型号和贴纸上的版本信息，区分网线、USB、串口转接盒和供电线，记录它们接到小主机的哪个口。网口雷达把雷达 IP、主机网卡 IP、子网、驱动中的数据端口记在私有记录里。USB 或串口雷达记录设备名、转接器型号、USB VID:PID，串口波特率从正在用的驱动配置确认。

### 小主机已经在跑 ROS 2 雷达或底盘驱动

先在车上查。这样可以把传感器本身和跨电脑 ROS 通信分别判断。用已确认的 ROS 环境；如果需要 `source`，从现有启动方式抄实际 `setup.bash` 路径。列出节点和带类型的话题。

```bash
ros2 node list
ros2 topic list -t
```

找类型为 `sensor_msgs/msg/LaserScan` 的二维扫描，或类型为 `sensor_msgs/msg/PointCloud2` 的点云，也记下厂商自定义数据类型。看到 `nav_msgs/msg/Odometry`、`sensor_msgs/msg/Imu`、`sensor_msgs/msg/JointState` 或厂商自定义底盘反馈，就一起记下话题名和发布者。`/scan` 和 `/odom` 都是常见名字，实际以车上的列表为准。

把下面的 `/scan` 改成实际的雷达话题。第一条查发布者，第二条看一帧的时间戳和坐标系，第三条看约 10 秒的数据频率。命令因 `timeout` 到时退出属于预期。较旧的 ROS 2 若不支持 `--once` 或 `--field`，可以用 `timeout 3s ros2 topic echo "$topic"` 看一小段输出。自定义消息若报类型缺失，记录报错和原有工作区路径。

```bash
topic='/scan'
ros2 topic info "$topic" -v
timeout 8s ros2 topic echo "$topic" --once --field header
timeout 10s ros2 topic hz "$topic"
```

如果现场已有可用的 RViz 或厂商查看器，让车保持静止，把纸箱放到雷达视野的某一侧再移开，截图或录一小段变化。用 RViz 时，二维话题加 `LaserScan`，点云话题加 `PointCloud2`。单看雷达时，可把 `Fixed Frame` 临时选为消息 `header.frame_id` 中的实际雷达坐标系。不需要先建图。若只能看到频率，记下频率和发布者，之后再补纸箱变化。对底盘话题同样记录发布者和类型，确认数据来源是否为真车。

### 有硬件，暂时没有 ROS 数据

- 如果车上有厂商工具或旧驱动，记下名称、版本、路径、原启动命令和报错。在现场人员确认该入口只启动雷达、底盘处于静止调试状态时，可以查看厂商工具里是否有随纸箱变化的轮廓。
- 如果有 ROS 1，先记录 `ROS_VERSION`、`ROS_DISTRO`、现有驱动和 `rostopic list` 输出。没有 ROS 也可以按型号、接线、旧软件入口和现场日志继续判断。
- 如果话题列表空着，记下是在桌面终端、SSH 还是容器里查的、用了哪份环境、是否有驱动在运行。先让数据在车上的原运行环境里出现。用笔记本做远端 RViz 是后一步，还要核对两边的 ROS 环境、`ROS_DOMAIN_ID` 和网络发现条件。

## 5. 用仓库里的线索对照你这台车

| 仓库现在能确认的事 | 现场需要补的证据 |
| --- | --- |
| 旧交接写过 NUC、CH340、`/dev/gimbal`、`/dev/ttyUSB0` 和 115200。另一个运行入口的哨兵配置用了 `can0`。这些来自不同的历史配置。 [视觉交接](../sources/sp_vision_25/交接文档.md#L130) · [哨兵配置](../sources/sp_vision_25/configs/sentry.yaml#L58) | 当前车实际连了哪个设备、线接到哪个板口、被哪个进程打开、该进程加载的哪份配置。名称相似的设备按实际线缆和进程区分。 |
| `sp_vision_25` 已有可选的 ROS 2 接口代码，哨兵入口依赖 `sp_msgs` 等包。 [构建入口](../sources/sp_vision_25/CMakeLists.txt#L131) · [ROS 2 接口](../sources/sp_vision_25/io/ros2/) | 当前编译的可执行文件、启动入口和 `sp_msgs` 所在工作区；另找车上已有的雷达驱动或导航工作区。 |
| `RM_SHAOBING` 的源码在 STM32 板内读四轮转速、算车体速度。归档的 USB 任务示例会打印设备状态。 [轮速与车体速度计算](../sources/RM_SHAOBING/application/chassis_task.c#L202) · [USB 状态输出](../sources/RM_SHAOBING/application/usb_task.c#L36) | 当前板子烧的是哪一版。已有小主机可见的轮速、里程计或 IMU 数据时，记下来源、单位、坐标系、频率和接口。仅看到设备名或各轮在线状态，运动反馈仍待确认。 |

**先把目前的两条线画出来**。写成 `雷达 → 接口/驱动 → 小主机上的数据` 与 `STM32 → 转接器/接口 → 小主机上的进程或数据` 即可。若某一段还找不到，就标「待确认」。

## 6. 具体要拿回哪些资料

| 优先级 | 要拿的东西 | 具体内容 |
| --- | --- | --- |
| 第一趟必拿 | 小主机身份和运行环境 | 机器型号、Ubuntu 或其他系统的准确版本、内核、CPU 架构、内存、空闲磁盘、裸机或容器。ROS 发行版、已装位置、实际使用的工作区、启动入口和当前状态。未知的项写「待确认」。 |
| 第一趟必拿 | 雷达照片与连接 | 品牌、完整型号、硬件或固件版本能查到就记；供电与数据线、转接盒、接在哪个主机口；相关 USB/串口或网卡信息。拍设备侧和主机侧两张照。 |
| 第一趟必拿 | 现有程序的路径和实际配置 | 优先找雷达驱动、导航工作区、底盘通信程序，然后找车上现在用的 `sp_vision_25`。每项记它的绝对路径、由哪个服务或脚本启动、对应 YAML、日志位置和是否在运行。 |
| 有数据就拿 | 雷达证据 | 节点/程序名、驱动或 SDK 版本、话题名、类型、`frame_id`、频率、一帧头部、挪动纸箱的截图或短视频。已有短包可保留相关传感器话题的原始记录。 |
| 有数据就拿 | 底盘和运动反馈 | 控制板与转接器型号，USB/CAN/UART 或其他链路，两端接线、Linux 设备名、当前通信参数、已有反馈样本。向队友拿当前移动协议的文档，核对反馈字段、指令单位、前后左右方向、遥控/上位机的控制权、失联与停车逻辑。 |
| 对照最新源码 | 车载导航、雷达、桥接和视觉工作副本 | 采集 **正在运行那份** 的分支、commit、本地改动、未跟踪的有效文件。复制相应的 `src/`、`launch/`、配置、`package.xml`、构建文件、`msg/`/`srv/`/`action/`、自定义 `sp_msgs`、自启脚本或 service、相关 udev 规则和构建/依赖说明。若用容器，记镜像标签或 digest、Dockerfile/Compose 和挂载的真实配置路径。 |
| 向电控同学要 | 正在板上运行的固件及其来源 | 控制板型号和版本、最后烧录日期、烧录人确认的 commit 或构建版本、对应的 STM32 工程和移动接口说明；有对应 `.hex` 或 `.bin` 就保留一份。已有固件文件的 `sha256sum` 可标识该文件。实车版本以烧录记录或板子已有的版本上报为准。 |
| 找得到就拿 | 真车几何和现有导航资产 | 底盘轮型、轮距轴距或现有 URDF、底盘前向、雷达安装位置和朝向、IMU 型号及安装位置、TF/外参；如有实车地图，保存完整 YAML 和它引用的图像，或原点云地图及相应参数。 |
| 用到时补 | 精确依赖和故障证据 | `uname`、ROS 软件包版本、雷达驱动/SDK 和当前参数，项目使用的编译器、CMake、Python 版本。按实际部署再补视觉的 OpenVINO、OpenCV、相机 SDK、标定文件。保留相关报错前后几行、时间和触发条件。 |

### 比对「车上最新」和「仓库归档」

仓库现成的视觉和电控是两份归档快照，来源在 [SOURCES.md](SOURCES.md)。每找到一个车载 Git 工程，在车上把 `project` 改成它的实际绝对路径，再运行以下命令。**工作区有改动时，commit 之外还要带回实际源码和相关配置**。不是 Git 仓库时，记录目录路径、部署时间线索、配置、运行入口和队友交接，保留一份当前工作副本。

```bash
project='/实际存在的项目目录'
git -C "$project" rev-parse --show-toplevel
git -C "$project" status --short --branch
git -C "$project" rev-parse HEAD
git -C "$project" diff HEAD --stat
```

如果找不到旧程序的位置，优先查第 3 节的启动路径，再让队友指出原工作区或交付包。STM32 源码有可能只在电控同学的电脑上，车载小主机通常只能看到与板子通信的程序和设备。先拿对应版本的工程和烧录记录，现场不刷机。

## 7. 怎么带回资料，给 AI 看哪些

有 SSH 时，可在**笔记本**另开终端，用 `scp` 从车上**拉回**已确认的文件。下面的 `caruser@192.168.1.42` 和远端文件路径是示例，改成实际值再运行。远端目录用 `scp -r` 前先确认里边装的是该项目的源码或配置。

```bash
archive='/home/cjx/哨兵项目私有归档/实车接入-首次'
mkdir -p -m 700 "$archive"
scp 'caruser@192.168.1.42:/home/caruser/robot_ws/src/lidar_driver/config/lidar.yaml' "$archive/"
```

非默认端口给 `scp` 加 `-P 实际端口`。图形方式可以用笔记本的文件管理器连接 `sftp://车上用户名@车载IP`，或使用 U 盘。运行入口、配置、实际源码和证据优先。整套系统、家目录、构建缓存和与这次接口无关的大体积日志可以留在车上。

把采集原件放进本机私有归档。给我看时，发**本地资料目录路径**和下方记录表即可。登录口令、私钥、Git 凭据、Wi-Fi 凭据和服务里的令牌留在原设备。以后要进公开仓库的截图和日志，用脱敏副本。[项目归档约定](DAILY_ARCHIVE_GUIDE.md#第四步按公开仓库的范围检查)

### 现场记录表

```text
日期 / 车号或代称：
登录情况：本地屏幕 / SSH 已连 / 失败，报错是……
小主机：型号……，系统……，内核……，架构……
ROS：发行版……，实际工作区……，是否容器……
雷达：铭牌型号……，接线……，驱动/工具和启动入口……
雷达数据：话题和类型……，发布者……，频率……，frame_id……，纸箱移开前后……
底盘：控制板/转接器……，主机设备名……，协议说明或负责人……
运动反馈：话题或来源……，实际读到的字段……，仍待确认……
车上在运行的工程：路径……，启动入口……，加载的配置……，分支/commit/未提交改动……
下位机固件：板上版本由谁确认……，对应源码和烧录记录在哪……
已拷回的文件与照片：本机资料目录……
遇到的报错 / 缺的资料：……
```

## 8. 采集完后怎么继续验收

| 阶段 | 满足什么才往下走 |
| --- | --- |
| 连通与盘点 | SSH 进入小主机，或在本地屏幕能运行采集命令；系统、现有启动入口、雷达型号和物理连线有记录。 |
| 雷达验收 | 小主机持续收到真实雷达数据。挪动纸箱能看到对应位置的扫描变化，并记录话题/格式、频率、坐标系和驱动。 |
| 运动反馈验收 | 确定主机能收到实车的轮速、车体速度或可用反馈，弄清单位、正负方向、频率和来源。没有现成输出时，先设计反馈接口。 |
| 底盘指令和停车验收 | 等已知的移动接口、控制权和停机方式确认后，由现场人员做短程低速测试，保留同一次测试的指令、实际运动、反馈和停止证据。 |
| 进入节点 3 | 雷达和底盘链路都验证后，再用真车做小场地建图、保存、载入、定位和近距离到点。 |

第一次只做到前两行也有价值。有雷达数据、没有底盘反馈，就从已经确认的主机接口和正在烧录的源码查回传。有雷达型号、还没有数据，就先定位驱动或网口配置。把实际结果带回来后，可以据此决定沿用旧环境、补一个雷达节点，还是先做底盘桥接。
