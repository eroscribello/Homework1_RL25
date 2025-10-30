from launch import LaunchDescription
from launch.actions import DeclareLaunchArgument, IncludeLaunchDescription, RegisterEventHandler
from launch.substitutions import LaunchConfiguration, PathJoinSubstitution
from launch.event_handlers import OnProcessExit
from launch_ros.actions import Node
from launch_ros.substitutions import FindPackageShare
from launch.launch_description_sources import PythonLaunchDescriptionSource

from launch.conditions import IfCondition, UnlessCondition
from launch.substitutions import LaunchConfiguration, PythonExpression


def generate_launch_description():
    # Argomenti configurabili
    gui_arg = DeclareLaunchArgument(
        name='gui',
        default_value='true',
    )
    
    control_mode_arg = DeclareLaunchArgument('control_mode', default_value='position', description='Select controller: position OR trajectory')
    
    control_mode_selected=LaunchConfiguration('control_mode')

    package_arg = DeclareLaunchArgument(
        'urdf_package',
        description='The package where the robot description is located',
        default_value='armando_description'
    )

    model_arg = DeclareLaunchArgument(
        'urdf_package_path',
        description='The path to the robot description relative to the package root',
        default_value='urdf/arm.urdf.xacro'
    )

    gz_args = DeclareLaunchArgument(
        'gz_args',
        default_value='-r -v 1 empty.sdf',
        description='Arguments for gz_sim'
    )

    # Lancio di Gazebo (Ignition)
    gazebo_ignition = IncludeLaunchDescription(
        PythonLaunchDescriptionSource([
            PathJoinSubstitution([
                FindPackageShare('ros_gz_sim'),
                'launch',
                'gz_sim.launch.py'
            ])
        ]),
        launch_arguments={'gz_args': LaunchConfiguration('gz_args')}.items()
    )

    # Spawn del robot nella simulazione
    gz_spawn_entity = Node(
        package='ros_gz_sim',
        executable='create',
        output='screen',
        arguments=[
            '-topic', '/robot_description',
            '-name', 'armando',
            '-z', '0.1',
            '-allow_renaming', 'true',
        ],
    )

    # Descrizione URDF
    description_launch_py = IncludeLaunchDescription(
        PathJoinSubstitution([
            FindPackageShare('urdf_launch'),
            'launch',
            'description.launch.py'
        ]),
        launch_arguments={
            'urdf_package': LaunchConfiguration('urdf_package'),
            'urdf_package_path': LaunchConfiguration('urdf_package_path')
        }.items()
    )

    # Controller ROS 2
    joint_state_broadcaster = Node(
        package="controller_manager",
        executable="spawner",
        arguments=[
            "joint_state_broadcaster",
            "--controller-manager",
            "/controller_manager"
        ],
    )

    position_controller = Node(
        package="controller_manager",
        executable="spawner",
        arguments=[
            "position_controller",
            "--controller-manager",
            "/controller_manager"
        ],
        condition=UnlessCondition(PythonExpression(["'",control_mode_selected,"'", " == 'trajectory'"]))
    )
    
    trajectory_controller = Node(
    	package="controller_manager",
    	executable="spawner",
    	arguments=[
    	"joint_trajectory_controller",
        "--controller-manager",
        "/controller_manager"
        ],
        condition=IfCondition(PythonExpression(["'",control_mode_selected,"'", " == 'trajectory'"]))
	)

    # Lancia i controller dopo lo spawn del modello
    
    
    
    

    delay_joint_state_broadcaster = RegisterEventHandler(
        event_handler=OnProcessExit(
            target_action=gz_spawn_entity,
            on_exit=[joint_state_broadcaster],
        )
    )
    
    delay_controller = RegisterEventHandler(
    event_handler=OnProcessExit(
        target_action=gz_spawn_entity,
        on_exit=[position_controller,trajectory_controller],
    )
)

    
    bridge_camera = Node(
        package='ros_ign_bridge',
        executable='parameter_bridge',
        arguments=[
            '/camera@sensor_msgs/msg/Image@gz.msgs.Image',
            '/camera_info@sensor_msgs/msg/CameraInfo@gz.msgs.CameraInfo',
            '--ros-args', 
            '-r', '/camera:=/videocamera',
        ],
        output='screen'
    )    

    return LaunchDescription([
        gui_arg,
        control_mode_arg,
        package_arg,
        model_arg,
        gz_args,
        gazebo_ignition,
        gz_spawn_entity,
        description_launch_py,
        delay_controller,
        delay_joint_state_broadcaster,
        bridge_camera,
    ])

