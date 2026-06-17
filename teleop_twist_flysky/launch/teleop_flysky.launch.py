from launch import LaunchDescription
from launch.actions import DeclareLaunchArgument
from launch.substitutions import LaunchConfiguration, PathJoinSubstitution
from launch_ros.actions import Node

def generate_launch_description():
    # Launch Configurations
    setup_path = LaunchConfiguration('setup_path')
    use_sim_time = LaunchConfiguration('use_sim_time')

    arg_setup_path = DeclareLaunchArgument(
        'setup_path',
        default_value='/etc/clearpath/'
    )

    arg_use_sim_time = DeclareLaunchArgument(
        'use_sim_time',
        choices=['true', 'false'],
        default_value='false',
        description='Use simulation time'
    )

    # Paths
    dir_platform_config = PathJoinSubstitution([
        setup_path, 'platform/config'])

    # Configs
    config_teleop_joy = [
        dir_platform_config,
        '/teleop_joy.yaml'
    ]

    node_teleop_twist_flysky = Node(     # (cambiado)
        package='teleop_twist_joy',   # (cambio) tu paquete
        executable='teleop_node',        # mismo ejecutable que teleop_twist_joy
        output='screen',
        name='teleop_twist_flysky_node', # (cambio)
        parameters=[
            config_teleop_joy,
            {'use_sim_time': use_sim_time},
            {'publish_stamped_twist': True},
        ],
        remappings=[
            ('joy', 'joy_teleop/joy'),
            ('cmd_vel', 'joy_teleop/cmd_vel_flysky'),  # (cambio) salida custom
        ]
    )

    ld = LaunchDescription()
    ld.add_action(arg_setup_path)
    ld.add_action(arg_use_sim_time)
    ld.add_action(node_teleop_twist_flysky)
    return ld
