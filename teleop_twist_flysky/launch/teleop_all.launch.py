from launch import LaunchDescription
from launch_ros.actions import Node
from launch.substitutions import LaunchConfiguration
from launch_ros.substitutions import FindPackageShare
import os
import time

ns = 'a200_3863'

def generate_launch_description():

    use_sim_time = LaunchConfiguration('use_sim_time', default='false')

    pkg_share = FindPackageShare('teleop_twist_flysky').find('teleop_twist_flysky') 
    teleop_config = os.path.join(pkg_share, 'config', 'teleop.yaml')

    print(teleop_config)
    print("-------------------------------")

    serial_port = '/dev/esp32_teleop' #/dev/ttyUSB0
    timeout = 15
    start = time.time()

    # Espera a que el puerto exista, PERO NO LO ABRE
    while not os.path.exists(serial_port):
        if time.time() - start > timeout:
            raise RuntimeError(f"Puerto {serial_port} no encontrado en {timeout}s")
        print(f"Esperando a que aparezca {serial_port}...")
        time.sleep(0.5)

    print(f"Puerto {serial_port} encontrado, lanzando micro-ROS Agent.")

    agent_node = Node(
        package='micro_ros_agent',
        executable='micro_ros_agent',
        name='micro_ros_agent_node',
        output='screen',
        arguments=['serial', '--dev', serial_port, '-v6']
    )

    teleop_node = Node(
        package='teleop_twist_joy',
        executable='teleop_node',
        output='screen',
        name='teleop_twist_flysky_node',
        namespace=ns,
        parameters=[teleop_config,
                    {'use_sim_time': use_sim_time},
                    {'publish_stamped_twist': True},
		    {'qos_overrides./joy.subscription.reliability': 'best_effort'},
                    {'qos_overrides./joy_teleop/joy_sky.subscription.reliability': 'best_effort'}], #{'qos_overrides./joy.subscriber.reliability': 'best_effort'}],
        remappings=[('joy', 'joy_teleop/joy_sky'),
                    ('cmd_vel', 'joy_teleop/cmd_vel_flysky')]
    )

   # 3. NUEVO: Nodo Radar de la rosbag
    monitor_bolsa_node = Node(
        package='teleop_twist_flysky',
        executable='monitor_bolsa.py',
        name='rosbag_monitor',
        output='screen'
    )

    ld = LaunchDescription()
    ld.add_action(agent_node)
    ld.add_action(teleop_node)
    ld.add_action(monitor_bolsa_node)
    return ld
