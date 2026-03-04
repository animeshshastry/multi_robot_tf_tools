import os

from ament_index_python.packages import get_package_share_directory

from launch import LaunchDescription
from launch.actions import DeclareLaunchArgument
from launch.substitutions import LaunchConfiguration, PythonExpression, EnvironmentVariable
from launch_ros.actions import Node, ComposableNodeContainer
from launch_ros.descriptions import ComposableNode


def generate_launch_description():

    map_relay_component = ComposableNode(
                                package='multi_robot_tf_tools',
                                namespace=LaunchConfiguration('namespace'),
                                plugin='MultirobotTFTools::MapTFController',
                                name=f"map_tf_relay",
                                parameters=[{
                                        "robot_id": LaunchConfiguration('robot_id'),
                                        "tf_prefix": LaunchConfiguration('tf_prefix'),
                                    }
                                ],
                            )
    tf_relay = ComposableNode(
                                package='multi_robot_tf_tools',
                                namespace=LaunchConfiguration('namespace'),
                                plugin='MultirobotTFTools::TFRelay',
                                name=f"tf_relay",
                                parameters=[{
                                        "robot_id": LaunchConfiguration('robot_id'),
                                        "tf_prefix": LaunchConfiguration('tf_prefix'),
                                    }
                                ],
                            )
    static_tf_relay = ComposableNode(
                                package='multi_robot_tf_tools',
                                namespace=LaunchConfiguration('namespace'),
                                plugin='MultirobotTFTools::StaticTFRelay',
                                name=f"static_tf_relay",
                                parameters=[{
                                        "robot_id": LaunchConfiguration('robot_id'),
                                        "tf_prefix": LaunchConfiguration('tf_prefix'),
                                    }
                                ],
                            )
    return LaunchDescription([
        DeclareLaunchArgument('robot_id', default_value=EnvironmentVariable('ROS_ROBOT_ID', default_value='')),
        DeclareLaunchArgument('namespace', default_value=EnvironmentVariable('ROS_NAMESPACE', default_value='')),
        DeclareLaunchArgument('tf_prefix', default_value=PythonExpression(['("', LaunchConfiguration('namespace'), '".strip("/") + "/").lstrip("/")'])),
        ComposableNodeContainer(
            namespace=LaunchConfiguration('namespace'),
            name='relay_system_container',
            package='rclcpp_components',
            executable='component_container',
            composable_node_descriptions=[map_relay_component, tf_relay, static_tf_relay],
            prefix=['stdbuf -o L'],
            output='screen',
            #  prefix="gdbgui --args",
        )
    ])   


