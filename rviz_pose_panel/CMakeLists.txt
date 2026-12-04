cmake_minimum_required(VERSION 3.20)
project(shao_bing_rviz_pose)

find_package(ament_cmake REQUIRED)
find_package(geometry_msgs REQUIRED)
find_package(nav2_bringup REQUIRED)
find_package(pluginlib REQUIRED)
find_package(Python3 REQUIRED COMPONENTS Interpreter)
find_package(Qt6 REQUIRED COMPONENTS Widgets)
find_package(rclcpp REQUIRED)
find_package(rviz_common REQUIRED)
find_package(tf2 REQUIRED)

add_library(${PROJECT_NAME} SHARED src/initial_pose_panel.cpp src/live_pose_panel.cpp)
set_target_properties(${PROJECT_NAME} PROPERTIES AUTOMOC ON)
target_compile_features(${PROJECT_NAME} PRIVATE cxx_std_17)
target_link_libraries(${PROJECT_NAME} PRIVATE
  ${geometry_msgs_TARGETS}
  pluginlib::pluginlib
  Qt6::Widgets
  rclcpp::rclcpp
  rviz_common::rviz_common
  tf2::tf2
)

pluginlib_export_plugin_description_file(rviz_common plugins.xml)

set(nav2_view "${nav2_bringup_DIR}/../rviz/nav2_default_view.rviz")
set(pose_view "${CMAKE_CURRENT_BINARY_DIR}/nav2_numeric_pose.rviz")
add_custom_command(OUTPUT "${pose_view}"
  COMMAND ${Python3_EXECUTABLE} "${CMAKE_CURRENT_SOURCE_DIR}/generate_view.py"
    "${nav2_view}" "${pose_view}"
  DEPENDS "${nav2_view}" "${CMAKE_CURRENT_SOURCE_DIR}/generate_view.py"
  VERBATIM
)
add_custom_target(numeric_pose_view ALL DEPENDS "${pose_view}")
configure_file(shao-bing-rviz-pose.desktop.in shao-bing-rviz-pose.desktop @ONLY)

install(TARGETS ${PROJECT_NAME} LIBRARY DESTINATION lib)
install(PROGRAMS bin/shao-bing-rviz-pose DESTINATION bin)
install(FILES "${pose_view}" DESTINATION share/${PROJECT_NAME})
install(FILES "${CMAKE_CURRENT_BINARY_DIR}/shao-bing-rviz-pose.desktop" DESTINATION share/applications)

ament_package()
