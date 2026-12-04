# 2026 年 12 月 4 日｜进度、临时记录和验证日志

完整文字版见 [当天详细复盘](当天详细复盘.md)。

## 今天做了什么

1. 从队里现有视觉上位机和 STM32 电控出发，确认项目总目标是哨兵实车自主移动与任务管理。划定导航先做仿真验证，再接实车。
2. 在 Nav2 的 TurtleBot3/Gazebo 环境中手动开车扫图，使用 SLAM Toolbox 建图。两组 YAML/PGM 保存在 [maps 目录](../virtual_robot/maps/)，目前的启动脚本使用第二组。
3. 助手在独立 Gazebo 中关闭 SLAM、加载第二张图，从约 `(0, 0, 0)` 初始化并发 `(1, 0, 0)`。日志显示开始规划和 `Goal succeeded`，验证地图存下后能被下一次运行使用。
4. 建立隔离的 Loopback 环境，演示仍由用户在 RViz 选起点和终点。修复了 Nav2 在首个位姿和 TF 到来前提前激活、等到超时而拒绝目标的问题。
5. 用户在 RViz 自己发目标，记录四次成功。自检记录覆盖虚拟雷达、里程计和到点；真实车载雷达数据、实车动作和反馈是后续现场工作。
6. 认识了地图、雷达、代价地图和路径的区别，以及有图、无图两种情况下是否开在线 SLAM。以新纸箱为例，理解固定底图可以复用，同时代价地图根据实时观测更新。
7. 对照 TDT 的导航和定位两份开源。导航获取已有二维图和起终点，做搜索、化简与平滑轨迹；定位项目包含点云建图、动态残影清理和先验定位。明确先用 TurtleBot3/Nav2 跑通基线，再用 TDT 源码对照理解。

## 今晚停点和下次动作

**基础仿真已通过。** 下一次用相同的 Gazebo 场景和静态底图空场跑一次 A 到 B，再在原路线加箱子。保留旁边的可通行空间，用同组起终点验证雷达、代价图、绕行和到点。现场实车阶段先让小主机读到雷达，再验证底盘运动反馈、低速移动和停车。详细的后续验收在 [项目路线](../docs/PROJECT_ROADMAP.md)。

## 验证证据

| 路径 | 证据 |
| --- | --- |
| [保存地图的 ROS 日志](logs/ros-host/map_saver_cli_40738_1796373932424.log) | 第二张图的保存过程。 |
| [独立 Gazebo 验证](logs/shao-bing-nav2-verify.kP2ks4/launch-output.log#L405) | 旧图 AMCL 导航成功的输出。 |
| [早一轮 Gazebo 调试](logs/shao-bing-nav2-verify.rXVWJx/launch-output.log) | 同一组复现实验的较早日志，供问题追溯。 |
| [独立 Loopback 验证](logs/shao-bing-loopback-check.kdzpzb2_/launch-output.log) | 用二维图加载并测试虚拟导航。 |
| [用户操作的导航日志](logs/loopback-runtime/bt_navigator_231_1796383817871.log#L23) | 四次用户选点完成。 |
| [修复后的自检](logs/loopback-runtime/check-launch.log#L335) | 等用户起点、激活 Nav2、目标成功。 |
| [整理到本地仓库后的重新自检](logs/local-copy-self-check/check-launch.log) | 在新目录完成地图加载、虚拟雷达和到点自检。 |
| [旧启动超时](logs/loopback-runtime/component_container_50_1796383066121.log#L407) | 激活提前导致等待坐标关系超时。 |
| [宿主 ROS 日志目录](logs/ros-host/) | 当天关联的 Gazebo、建图、地图保存、RViz 与诊断记录。 |
| [图像和交互示例](assets/) | 当天截图和示范 HTML，包含雷达距离示例与测试场地。 |

本目录的日志已经替换主机名和用户主目录，保留时间、导航结果与原始行号。截图原样保留。原始日志和原始交接快照在仓库外的本机私有归档中。
