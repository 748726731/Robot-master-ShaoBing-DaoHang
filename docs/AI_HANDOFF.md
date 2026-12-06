# 给下一位 AI 的总阅读文档

## 先读这几份资料

1. [项目 README](../README.md) 给出总目标、当前停点和目录。
2. [实现与验收路线](PROJECT_ROADMAP.md) 定义每个验收节点的输入、通过条件和证据。
3. [12 月 5 日复盘](../12.5/README.md) 给出仿真收尾、首次上车尝试、脱敏日志与当前卡点。[12 月 4 日复盘](../12.4/README.md) 保留历史基线。
4. [源码来源](SOURCES.md) 标明本地工作副本、第三方快照及其构建依赖。
5. [实车接入指南与现场采集清单](REAL_ROBOT_CONNECTION_GUIDE.md) 说明节点 2 怎么登录车载小主机、采集版本和数据、拿回实际部署文件。

只有读到相应任务时，再打开视觉、电控或 TDT 源码。先根据项目证据确定该查哪条链路。

需要整理新一天的工作时，按 [每日归档与交接指南](DAILY_ARCHIVE_GUIDE.md) 操作。

## 项目要完成什么

项目是 RoboMaster 哨兵，不是一个 TurtleBot3 练习项目。TurtleBot3 是先跑通导航的仿真平台。已有视觉上位机和 STM32 电控代码，目标是做出可运行在实车上的自主移动能力，再接状态和移动任务。最终演示是车在已知场地开机、确认位置、等待开始、接受程序发送的目标、按结果切换下一项任务、结束时停车。

用户要按验收节点推进。讲解要具体，尤其要分清 **用户做了什么、辅助测试证明了什么、源码表达了什么、实车上仍待确认什么**。

## 已有证据和现在的缺口

- 用户在 Gazebo 的 TurtleBot3 示例里操作小车，让 SLAM Toolbox 扫图，并保存了第二张地图。
- 独立 Gazebo 验证关 SLAM、载入该图，初始位姿约 `(0, 0, 0)`，目标 `(1, 0, 0)`，返回 `Goal succeeded`。日志中的实估位置约为 `(0.03, 0.01)`。
- 用户在活动图形会话自己选择起点和终点，记录四次 `Goal succeeded`。
- Loopback 隔离运行用宿主 ROS 2。启动器先等手动选初始位姿和首条模拟里程计，再激活导航。旧的激活超时已定位并修复。
- 12 月 5 日操作者确认旧图绕障。当天实测日志确认 `NavigateThroughPoses` 的 2 个位姿和 `FollowWaypoints` 的 11 个航点均完成。[多点日志](../12.5/logs/multi-goal.log)
- 当晚实车已上电并拍摄接口，操作者确认车载机是 Jetson Orin Nano Super。现场用旧主机名和 SSH 路径尝试登录，未进入车载终端。当前节点 2，先确认 Jetson 的登录入口。真实雷达型号、驱动、系统版本、里程计和下位机回传仍需现场验证。[实车尝试复盘](../12.5/当天详细复盘.md#夜间第一次到实车边卡在进入主机)

## 按任务找入口

| 想做什么 | 先看哪里 |
| --- | --- |
| 运行仿真 | [run.sh](../virtual_robot/run.sh)、[launch_sim.py](../virtual_robot/launch_sim.py)、[check_sim.py](../virtual_robot/check_sim.py) |
| 检查地图格式 | [当前地图 YAML](../virtual_robot/maps/tb3_second_map.yaml) 及旁边的 PGM；第一张图也在同一目录 |
| 看实际用户的成功到点 | [RViz 导航日志](../12.4/logs/loopback-runtime/bt_navigator_231_1796383817871.log) |
| 排查旧的激活超时 | [启动超时日志](../12.4/logs/loopback-runtime/component_container_50_1796383066121.log) |
| 看数字起点和实时位姿 | [RViz 面板目录](../rviz_pose_panel/) |
| 登录真车小主机，采集雷达和正在使用的文件 | [实车接入指南](REAL_ROBOT_CONNECTION_GUIDE.md) |
| 寻找实车底盘反馈和底盘接口线索 | [下位机应用目录](../sources/RM_SHAOBING/application/) |
| 确认视觉项目在系统中的角色 | [视觉上位机目录](../sources/sp_vision_25/) |
| 对照路径搜索和轨迹生成的算法 | [TDT 示例入口](../third_party/tdt-nav-kit/main.cpp)、[A* 文档](../third_party/tdt-nav-kit/doc/Astar.md)、[轨迹优化](../third_party/tdt-nav-kit/doc/MinimumSnap.md) |
| 理解点云建图和入场定位 | [TDT 定位设计](../third_party/z-localization/docs/design.md) |

## 继续工作时的顺序

1. 向原部署人员确认 Jetson 的登录路径。用可用的终端入口采集版本、实际配置和启动项，再验证真实雷达数据。[实车接入指南](REAL_ROBOT_CONNECTION_GUIDE.md)
2. 分别验证运动反馈与低速移动、停车。确认后再做实车建图、定位和近距离到点。
3. 在仿真上给导航任务封装等待、发目标、处理结果和取消。可与等实车的时间并行。实车跑通后再接现场状态和整机启动。
4. Nav2 是当前可运行的基线；TDT 源码用于学习和对照。先拿现成地图和路线给概念找到对应位置，再深入 A*、路线化简、轨迹优化。TDT 两个快照没有接进当前仿真。

## 操作约定

- 正常 RViz 流程由用户选择起点和终点；固定坐标只用于自检及明确的复现实验。
- Loopback 从地图生成虚拟扫描，适合测路线与任务流程。新物体的传感器对照用 Gazebo。
- 用相对路径阅读此仓库。仓库中的 [日志索引](../12.4/README.md#验证证据) 指向已脱敏的日志，保留历史行号和验证结果。
- 原始日志、实车接口照片、现场网络排查和远程访问资料保存于仓库外的本机私有归档。
