# RoboMaster 哨兵导航

项目目标是在队里的哨兵实车上打通自主移动和移动任务。车在已知场地完成定位后等待任务，由程序发送目标、处理导航结果、切换下一步，并在任务结束时停车。已有视觉上位机和 STM32 电控，当前工作重点是导航、实车接口和移动任务。

**当前停点（2026 年 12 月 5 日晚）**　仿真完成旧图定位、单点、绕障和多点导航。实车已上电，操作者确认车载机为 Jetson Orin Nano Super，旧登录入口的尝试未成功。节点 2 当前要先确认这台 Jetson 的可用终端入口，再读取系统、雷达和底盘反馈。

## 从哪里开始看

| 内容 | 入口 |
| --- | --- |
| 给下一位 AI 的总阅读文档 | [AI_HANDOFF.md](docs/AI_HANDOFF.md) |
| 每天怎么做归档和更新交接 | [DAILY_ARCHIVE_GUIDE.md](docs/DAILY_ARCHIVE_GUIDE.md) |
| 总目标、实现顺序和六个验收节点 | [PROJECT_ROADMAP.md](docs/PROJECT_ROADMAP.md) |
| 第一次怎么连车载小主机，现场要带回哪些资料 | [实车接入指南与现场采集清单](docs/REAL_ROBOT_CONNECTION_GUIDE.md) |
| 最近的仿真日志、首次实车尝试与下一步 | [12 月 5 日归档](12.5/README.md) |
| 上游仓库、版本、许可证和归档范围 | [SOURCES.md](docs/SOURCES.md) |
| 12 月 4 日进度、操作记录和日志索引 | [12.4/README.md](12.4/README.md) |

## 目录

| 路径 | 内容 |
| --- | --- |
| [virtual_robot/](virtual_robot/) | 隔离运行脚本、Nav2 配置生成、无界面自检、两组二维地图和 TurtleBot3 场景参考。 |
| [rviz_pose_panel/](rviz_pose_panel/) | RViz 的数字起点和实时位姿面板。 |
| [sources/sp_vision_25/](sources/sp_vision_25/) | 本机同济视觉上位机工作副本。 |
| [sources/RM_SHAOBING/](sources/RM_SHAOBING/) | 本机哨兵 STM32 下位机工作副本。 |
| [third_party/tdt-nav-kit/](third_party/tdt-nav-kit/) | 东北大学 TDT 的二维栅格路径搜索与轨迹优化。 |
| [third_party/z-localization/](third_party/z-localization/) | 东北大学 TDT 的雷达惯性定位、点云建图和先验地图工具。 |
| [12.4/](12.4/) | 当天复盘、脱敏的 ROS 和仿真日志、截图及交互图。 |
| [12.5/](12.5/) | 自定义场地、旧图导航、多点到达、实车接入的复盘和仿真证据。 |

## 启动现有仿真

当前脚本使用宿主 Ubuntu 上的 ROS 2 Lyrical、Nav2、Bubblewrap。图形模式另外需要可用的桌面显示。在本仓库根目录执行：

```bash
./virtual_robot/run.sh
```

RViz 出图后，用 **2D Pose Estimate** 选起点和朝向。看到导航 **Active** 后，用 **Nav2 Goal** 选终点。无界面验证用：

```bash
./virtual_robot/run.sh --check
```

自检会选固定坐标来验证启动、虚拟雷达、里程计和到点；手动演示仍由操作者选点。仿真所需的系统软件由宿主提供。

## 本地审阅

这是目标仓库的本地整理副本。仓库里的日志保留原始时间、导航结果和行号，机器名称与用户主目录已作通用替换。远程访问资料、原始交接快照和原始日志保存在仓库外的本机私有归档中。源码和截图按用户选定的范围原样保留。
