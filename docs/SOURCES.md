# 源码来源和归档范围

| 本仓库目录 | 来源 | 快照和许可 |
| --- | --- | --- |
| [sources/sp_vision_25](../sources/sp_vision_25/) | 本机视觉项目 `sp_vision_25` 的当前工作树；上游 [TongjiSuperPower/sp_vision_25](https://github.com/TongjiSuperPower/sp_vision_25)。 | 本地 HEAD 基准 `604e11943b7dc3a8b466cce6d72079e5d271b2b7`，含本地工作树改动；[原 MIT 许可](../sources/sp_vision_25/LICENSE)。 |
| [sources/RM_SHAOBING](../sources/RM_SHAOBING/) | 本机电控项目 `robot-master/RM_SHAOBING` 的当前工作树；其父仓库关联 [队内 Gitee 源码](https://gitee.com/zeng-guoren/hzcu_-rm)。 | 父仓库 HEAD 基准 `708c260a2c4af0dffb0511c0e44ac793d5d2e47f`，记录为本机工作副本；[原许可](../sources/RM_SHAOBING/license.txt) 和各依赖许可随源码保留。 |
| [third_party/tdt-nav-kit](../third_party/tdt-nav-kit/) | [东北大学 TDT 导航开源](https://github.com/T-DT-Algorithm-2026/tdt-nav-kit)，对应 [论坛发布](https://bbs.robomaster.com/article/1969284?source=4)。 | 上游提交 `b85e90df6dda5dba9345fde92122e0e5337b8b24) 的 Git 归档；[MIT 许可](../third_party/tdt-nav-kit/LICENCE)。 |
| [third_party/z-localization](../third_party/z-localization/) | [东北大学 TDT 激光惯性定位](https://github.com/mozihe/z-localization)。 | 上游提交 `76e126328b670adc92981d9b4900cc059a6f2343) 的 Git 归档；[GPL-2.0-only 许可](../third_party/z-localization/LICENSE)。 |
| [virtual_robot/worlds](../virtual_robot/worlds/) | 宿主 ROS 2 Lyrical 的 `nav2_minimal_tb3_sim` 1.3.0，自带 TurtleBot3 sandbox xacro。 | 场景参考文件和 [Apache-2.0 许可](../virtual_robot/worlds/LICENSE-Apache-2.0)。Gazebo 插件和其余资源由 ROS 包提供。 |

TDT 导航快照保留上游 `.gitmodules` 与构建脚本。这个提交的树中没有 OSQP 与 osqp-eigen 的 Git 入口，`3rd/` 中仅有占位。需要编译时，依据 [TDT README](../third_party/tdt-nav-kit/README.md) 的手工依赖说明安装对应版本。当前项目的 Nav2 仿真无需 TDT 或 OpenCV 参与。

永久目录保留源码、配置、模型资源、地图和项目文档。运行 home、编译目录、Python 缓存、旧源码打包副本和外部仓库的 `.git` 历史无需随快照提交。原隔离环境的源码副本与当前两份快照做过文件内容比对，相同文件集中在 `sources/`。

涉及远程设备访问的旧资料原件保存在仓库外的本机私有归档中。上游的忽略规则与许可保留。如果后续要对公开仓库提交本机项目副本，先确认哪些被上游规则排除的配置、脚本或资产确实需要随仓库分发。
