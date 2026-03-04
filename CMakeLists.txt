cmake_minimum_required(VERSION 3.17)
project(multi_robot_tf_tools LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(rclcpp_components REQUIRED)
find_package(std_msgs REQUIRED)
find_package(std_srvs REQUIRED)
find_package(geometry_msgs REQUIRED)
find_package(tf2_ros REQUIRED)
find_package(tf2_msgs REQUIRED)
find_package(tf2_eigen REQUIRED)
include_directories(
  include
)

add_library(map_tf_controller SHARED
  src/map_tf_controller.cpp
)
ament_target_dependencies(map_tf_controller
  rclcpp
  rclcpp_components
  tf2_msgs
  tf2_ros
  geometry_msgs
  tf2_eigen
)
rclcpp_components_register_node(map_tf_controller PLUGIN "MultirobotTFTools::MapTFController" EXECUTABLE map_tf_controller_node)
set(node_plugins "${node_plugins}MultirobotTFTools::MapTFController;$<TARGET_FILE:map_tf_controller>\n")

add_library(static_tf_relay SHARED
  src/static_tf_relay.cpp
)
ament_target_dependencies(static_tf_relay
  rclcpp
  rclcpp_components
  tf2_msgs
  tf2_ros
  geometry_msgs
)
rclcpp_components_register_node(static_tf_relay PLUGIN "MultirobotTFTools::StaticTFRelay" EXECUTABLE static_tf_relay_node)
set(node_plugins "${node_plugins}MultirobotTFTools::StaticTFRelay;$<TARGET_FILE:static_tf_relay>\n")

add_library(tf_relay SHARED
  src/tf_relay.cpp
)
ament_target_dependencies(tf_relay
  rclcpp
  rclcpp_components
  tf2_msgs
  tf2_ros
  geometry_msgs
)
rclcpp_components_register_node(tf_relay PLUGIN "MultirobotTFTools::TFRelay" EXECUTABLE tf_relay_node)
set(node_plugins "${node_plugins}MultirobotTFTools::TFRelay;$<TARGET_FILE:tf_relay>\n")

install(TARGETS
  tf_relay
  static_tf_relay
  map_tf_controller
  ARCHIVE DESTINATION lib
  LIBRARY DESTINATION lib
  RUNTIME DESTINATION bin
)

# install(DIRECTORY include/
#   DESTINATION include/
# )

install(DIRECTORY launch
  DESTINATION share/${PROJECT_NAME}
)

#install(DIRECTORY config
#  DESTINATION share/${PROJECT_NAME}
#)

file(GENERATE
  OUTPUT
  "${CMAKE_CURRENT_BINARY_DIR}/test_ament_index/$<CONFIG>/share/ament_index/resource_index/node_plugin/${PROJECT_NAME}"
  CONTENT "${node_plugins}")

ament_python_install_package(${PROJECT_NAME} SCRIPTS_DESTINATION lib/${PROJECT_NAME})

ament_package()
