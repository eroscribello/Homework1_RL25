from launch import LaunchDescription
from launch.actions import DeclareLaunchArgument, GroupAction, ExecuteProcess
from launch.substitutions import Command, FindExecutable, LaunchConfiguration, PathJoinSubstitution, PythonExpression
from launch_ros.actions import Node, PushRosNamespace
from launch_ros.substitutions import FindPackageShare
import os
from ament_index_python.packages import get_package_share_directory
from launch.launch_description_sources import PythonLaunchDescriptionSource
from launch.actions import (
    DeclareLaunchArgument,
    IncludeLaunchDescription,
)
from launch.actions import RegisterEventHandler
from launch.event_handlers import OnProcessExit
import xacro
from launch.conditions import IfCondition, UnlessCondition
from launch_ros.parameter_descriptions import ParameterValue

def generate_launch_description():
    

    armando_description_path = os.path.join(
        get_package_share_directory("armando_description"))
          	
    xacro_path = os.path.join(armando_description_path, "urdf", "arm.urdf.xacro")

       
    rviz_config = os.path.join(armando_description_path, "config", "standing.rviz")
    
    robot_description_content = ParameterValue(
        Command(['xacro ', xacro_path]),
        value_type=str
    )
    
    
    robot_description_arm_xacro = {"robot_description": robot_description_content}  
    
    nodes_to_start = []
    
    joint_state_publisher_node = Node(
        package='joint_state_publisher',
        executable='joint_state_publisher',
        name='joint_state_publisher',
        parameters=[robot_description_arm_xacro,{"use_sim_time": True},{'zeros.j0':.9, 'zeros.j1':.2, 'zeros.j2':.7,'zeros.j3':.6}]
    )
    
    
    robot_state_publisher_node = Node(
        package="robot_state_publisher",
        executable="robot_state_publisher",
        output="both",
        parameters=[robot_description_arm_xacro,{"use_sim_time": True}]
    )
    
    first_clock_node = ExecuteProcess(
            cmd=[
                'ros2', 'topic', 'pub', '-t', '1', '/clock',
                'rosgraph_msgs/Clock',
                'clock: {sec: 1, nanosec: 200000000}'
            ],
            output='screen'
        )
    
  

    rviz_node = Node(
        package="rviz2",
        executable="rviz2",
        name="rviz2",
        output="log",
        arguments=["-d", rviz_config],
        parameters = [{"use_sim_time": True}]
    )
    
 
    nodes_to_start = [
    	joint_state_publisher_node,
        robot_state_publisher_node,  
        rviz_node,
        first_clock_node
    ]
        
    return LaunchDescription(nodes_to_start) 
