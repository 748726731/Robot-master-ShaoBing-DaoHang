import os
from pathlib import Path
import sys
from tempfile import NamedTemporaryFile

from ament_index_python.packages import get_package_share_path
from launch import LaunchDescription
from launch.actions import DeclareLaunchArgument, ExecuteProcess, IncludeLaunchDescription, RegisterEventHandler
from launch.conditions import IfCondition
from launch.event_handlers import OnProcessExit
from launch.launch_description_sources import PythonLaunchDescriptionSource
from launch.substitutions import LaunchConfiguration
from launch_ros.actions import LifecycleNode, Node
from nav2_bringup.navigation_launch import get_lifecycle_nodes
import yaml


WORKSPACE = Path(__file__).resolve().parent


def make_params():
    defaults = get_package_share_path("nav2_bringup") / "params" / "nav2_params.yaml"
    params = yaml.safe_load(defaults.read_text())
    controller = params["controller_server"]["ros__parameters"]["FollowPath"]
    controller.update(
        motion_model="omni",
        omni={"plugin": "mppi::OmniMotionModel"},
        vx_max=0.35,
        vx_min=-0.25,
        vy_max=0.3,
    )
    smoother = params["velocity_smoother"]["ros__parameters"]
    smoother.update(
        max_velocity=[0.35, 0.3, 1.0],
        min_velocity=[-0.25, -0.3, -1.0],
        max_accel=[1.0, 0.8, 2.0],
        max_decel=[-1.0, -0.8, -2.0],
    )
    params["loopback_simulator"] = {"ros__parameters": {"publish_scan": True}}

    with NamedTemporaryFile(mode="w", suffix=".yaml", prefix="shao-bing-", delete=False) as output:
        yaml.safe_dump(params, output, sort_keys=False)
        return output.name


def generate_launch_description():
    bringup = get_package_share_path("nav2_bringup")
    loopback = get_package_share_path("nav2_loopback_sim") / "loopback_simulation.launch.py"
    robot = get_package_share_path("nav2_minimal_tb3_sim") / "urdf" / "turtlebot3_waffle.urdf"
    params_file = make_params()
    sim_time = {"use_sim_time": True}
    wait_for_pose = ExecuteProcess(
        cmd=[sys.executable, str(WORKSPACE / "launch_sim.py"), "--wait-for-pose"],
        output="screen",
    )

    def start_navigation(event, context):
        if event.returncode != 0 or context.is_shutdown:
            return []
        return [
            IncludeLaunchDescription(
                PythonLaunchDescriptionSource(str(bringup / "launch" / "navigation_launch.py")),
                launch_arguments={
                    "params_file": params_file,
                    "graph": str(bringup / "graphs" / "turtlebot3_graph.geojson"),
                    "use_sim_time": "True",
                    "use_composition": "False",
                }.items(),
            ),
            Node(
                package="nav2_lifecycle_manager", executable="lifecycle_manager", name="lifecycle_manager_nav2",
                parameters=[sim_time, {"autostart": True, "node_names": list(get_lifecycle_nodes(context))}],
                output="screen",
            ),
        ]

    return LaunchDescription([
        DeclareLaunchArgument("use_rviz", default_value="True"),
        Node(
            package="robot_state_publisher", executable="robot_state_publisher",
            parameters=[sim_time, {"robot_description": robot.read_text()}],
        ),
        LifecycleNode(
            package="nav2_map_server", executable="map_server", name="map_server", namespace="",
            parameters=[sim_time, {"yaml_filename": str(WORKSPACE / "maps" / "tb3_second_map.yaml")}],
            autostart=True,
            output="screen",
        ),
        IncludeLaunchDescription(
            PythonLaunchDescriptionSource(str(loopback)),
            launch_arguments={"params_file": params_file}.items(),
        ),
        IncludeLaunchDescription(
            PythonLaunchDescriptionSource(str(bringup / "launch" / "rviz_launch.py")),
            launch_arguments={"namespace": "", "use_sim_time": "True"}.items(),
            condition=IfCondition(LaunchConfiguration("use_rviz")),
        ),
        RegisterEventHandler(OnProcessExit(target_action=wait_for_pose, on_exit=start_navigation)),
        wait_for_pose,
    ])


def wait_for_user_pose():
    import rclpy
    from nav_msgs.msg import Odometry
    from rclpy.qos import qos_profile_sensor_data
    from rclpy.task import Future

    with rclpy.init(args=[]):
        node = rclpy.create_node("shao_bing_sim_pose_gate")
        has_pose = Future()
        # Loopback starts publishing odometry after it receives the operator's initial pose.
        node.create_subscription(Odometry, "/odom", has_pose.set_result, qos_profile_sensor_data)
        print("Waiting for a starting pose from RViz (2D Pose Estimate).", flush=True)
        rclpy.spin_until_future_complete(node, has_pose)
        if not has_pose.done():
            return 1
        print("Starting pose received. Starting navigation.", flush=True)
        return 0


if __name__ == "__main__":
    if "--wait-for-pose" in sys.argv[1:]:
        sys.exit(wait_for_user_pose())
    else:
        use_rviz = "False" if "--headless" in sys.argv[1:] else "True"
        os.execvp("ros2", ["ros2", "launch", str(Path(__file__).resolve()), f"use_rviz:={use_rviz}"])
