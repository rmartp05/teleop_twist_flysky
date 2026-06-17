#!/usr/bin/env python3
import rclpy
from rclpy.node import Node
from std_msgs.msg import Bool

class RosbagMonitor(Node):
    def __init__(self):
        super().__init__('rosbag_monitor')
        # Publicador que habla con el ESP32
        self.publisher_ = self.create_publisher(Bool, '/a200_3863/rosbag_status', 10)
        # Revisa los nodos cada 1 segundo
        self.timer = self.create_timer(1.0, self.check_rosbag)
        self.was_recording = False
        self.get_logger().info('Radar activado. Buscando grabaciones de rosbag...')

    def check_rosbag(self):
        # Escanea todos los nodos de la red ROS 2
        node_names = self.get_node_names()
        
        # Busca si alguno se llama "rosbag2_recorder"
        is_recording = any('rosbag2_recorder' in name for name in node_names)
        
        # Le manda el resultado al ESP32
        msg = Bool()
        msg.data = is_recording
        self.publisher_.publish(msg)
        
        if is_recording and not self.was_recording:
            self.get_logger().info('¡Grabación detectada! Mandando "o" a la pantalla.')
            self.was_recording = True
        elif not is_recording and self.was_recording:
            self.get_logger().info('¡Grabación detenida! Mandando "x" a la pantalla.')
            self.was_recording = False

def main(args=None):
    rclpy.init(args=args)
    monitor = RosbagMonitor()
    rclpy.spin(monitor)
    monitor.destroy_node()
    rclpy.shutdown()

if __name__ == '__main__':
    main()
