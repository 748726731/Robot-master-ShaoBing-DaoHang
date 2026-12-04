import math
import os
from pathlib import Path
import signal
import subprocess
import sys
import time

import rclpy
from action_msgs.msg import GoalStatus
from geometry_msgs.msg import PoseWithCovarianceStamped
from lifecycle_msgs.msg import State
from lifecycle_msgs.srv import GetState
from nav2_msgs.action import NavigateToPose
from nav_msgs.msg import OccupancyGrid, Odometry
from rclpy.action import ActionClient
from rclpy.qos import DurabilityPolicy, QoSProfile, qos_profile_sensor_data
from sensor_msgs.msg import LaserScan


def verify_navigation():
    node = rclpy.create_node("verify_shao_bing_sim", cli_args=["--ros-args", "-p", "use_sim_time:=true"])
    received = {}
    node.create_subscription(
        OccupancyGrid, "/map", lambda msg: received.update(map=msg),
        QoSProfile(depth=1, durability=DurabilityPolicy.TRANSIENT_LOCAL),
    )
    node.create_subscription(LaserScan, "/scan", lambda msg: received.update(scan=msg), qos_profile_sensor_data)
    node.create_subscription(Odometry, "/odom", lambda msg: received.update(odom=msg), qos_profile_sensor_data)
    initial_pose = node.create_publisher(PoseWithCovarianceStamped, "/initialpose", 5)
    state_client = node.create_client(GetState, "/bt_navigator/get_state")
    navigator = ActionClient(node, NavigateToPose, "/navigate_to_pose")

    def wait_for(condition, seconds):
        deadline = time.monotonic() + seconds
        while not condition() and time.monotonic() < deadline:
            rclpy.spin_once(node, timeout_sec=0.2)
        return condition()

    if not wait_for(lambda: "map" in received and initial_pose.get_subscription_count(), 18):
        raise RuntimeError("The map or pose subscriber did not start")
    grid = received["map"].info
    print(f"Map loaded: {grid.width} × {grid.height}, {grid.resolution:.2f} m/cell")

    if wait_for(lambda: "odom" in received or state_client.service_is_ready(), 2):
        raise RuntimeError("Navigation or odometry started before a pose was chosen")
    print("The map is visible while the simulator waits for a manually selected pose.")

    start_x, start_y = 0.15, 0.05
    pose = PoseWithCovarianceStamped()
    pose.header.frame_id = "map"
    pose.header.stamp = node.get_clock().now().to_msg()
    pose.pose.pose.position.x = start_x
    pose.pose.pose.position.y = start_y
    pose.pose.pose.orientation.w = 1.0
    initial_pose.publish(pose)

    def scan_hits():
        scan = received.get("scan")
        if scan is None:
            return 0
        return sum(math.isfinite(value) and scan.range_min <= value <= scan.range_max for value in scan.ranges)

    if not wait_for(lambda: "odom" in received and scan_hits(), 12):
        raise RuntimeError("The virtual robot did not initialize with a scan and odometry")
    scan = received["scan"]
    arc = math.degrees(scan.angle_max - scan.angle_min)
    if arc < 350:
        raise RuntimeError(f"Expected a full-circle laser scan, got {arc:.1f}°")
    print(f"Virtual /scan: {arc:.1f}°, {scan_hits()}/{len(scan.ranges)} valid returns")

    if not state_client.wait_for_service(timeout_sec=5):
        raise RuntimeError("The navigator did not start")
    deadline = time.monotonic() + 15
    while time.monotonic() < deadline:
        state = state_client.call_async(GetState.Request())
        if wait_for(state.done, 1) and state.result().current_state.id == State.PRIMARY_STATE_ACTIVE:
            break
        time.sleep(0.2)
    else:
        raise RuntimeError("The navigator never became active")
    if not navigator.wait_for_server(timeout_sec=3):
        raise RuntimeError("The NavigateToPose action is unavailable")

    goal = NavigateToPose.Goal()
    goal.pose.header.frame_id = "map"
    goal.pose.header.stamp = node.get_clock().now().to_msg()
    goal.pose.pose.position.x = 1.0
    goal.pose.pose.orientation.w = 1.0
    handle = navigator.send_goal_async(goal)
    if not wait_for(handle.done, 5) or not handle.result().accepted:
        raise RuntimeError("The navigator rejected the test goal")
    result = handle.result().get_result_async()
    if not wait_for(result.done, 18) or result.result().status != GoalStatus.STATUS_SUCCEEDED:
        raise RuntimeError("Navigation did not succeed")
    end = received["odom"].pose.pose.position
    map_x, map_y = start_x + end.x, start_y + end.y
    if math.hypot(map_x - 1.0, map_y) > 0.35:
        raise RuntimeError(f"Unexpected final map position: ({map_x:.2f}, {map_y:.2f})")
    print(f"NavigateToPose succeeded from the selected pose, final map position = ({map_x:.2f}, {map_y:.2f}) m")


if __name__ == "__main__":
    log_path = Path(os.environ["ROS_LOG_DIR"]) / "check-launch.log"
    with log_path.open("w") as launch_log:
        sim = subprocess.Popen(
            [sys.executable, "/workspace/launch_sim.py", "--headless"],
            stdout=launch_log, stderr=subprocess.STDOUT, start_new_session=True,
        )
        print(f"Launch log: {log_path}")
        try:
            with rclpy.init():
                verify_navigation()
        finally:
            if sim.poll() is None:
                os.killpg(sim.pid, signal.SIGINT)
                try:
                    sim.wait(timeout=8)
                except subprocess.TimeoutExpired:
                    os.killpg(sim.pid, signal.SIGKILL)
                    sim.wait()
