#include "rclcpp/rclcpp.hpp"
#include "std_msgs/msg/int32_multi_array.hpp"
#include "sensor_msgs/msg/joy.hpp"

class FlySkyNode : public rclcpp::Node
{
public:
    FlySkyNode() : Node("flysky_node")
    {
        // Suscripción al topic ibus_channels
        ibus_sub_ = this->create_subscription<std_msgs::msg::Int32MultiArray>(
            "/ibus_channels", 10,
            std::bind(&FlySkyNode::ibus_callback, this, std::placeholders::_1));

        // Publicación en el topic Joy que usa el robot
        joy_pub_ = this->create_publisher<sensor_msgs::msg::Joy>(
            "/a200_3863/joy_teleop/joy", 10);

        RCLCPP_INFO(this->get_logger(), 
            "FlySky Node iniciado → /ibus_channels → /a200_3863/joy_teleop/joy");
    }

private:
    void ibus_callback(const std_msgs::msg::Int32MultiArray::SharedPtr msg)
    {
        sensor_msgs::msg::Joy joy_msg;
        joy_msg.header.stamp = this->now();

        // Ejes: joystick derecho (canales 2 y 3)
        joy_msg.axes.resize(2);
        joy_msg.buttons.resize(2); // dos botones: canal 5 y canal 8

        // Comprobación de error (canal 0 del mensaje)
        bool error = (msg->data.size() > 0 && msg->data[0] == 1);

        if (!error && msg->data.size() >= 9) // nos aseguramos de tener suficientes canales
        {
            // Normalización a [-1,1]
            joy_msg.axes[0] = (msg->data[2] - 500.0) / 500.0; // canal 2 → eje 0
            joy_msg.axes[1] = (msg->data[3] - 500.0) / 500.0; // canal 3 → eje 1

            // Mapear botones
            joy_msg.buttons[0] = (msg->data[5] > 500) ? 1 : 0; // canal 5 → botón 0
            joy_msg.buttons[1] = (msg->data[8] > 500) ? 1 : 0; // canal 8 → botón 1
        }
        else
        {
            // Error: todo a neutro
            joy_msg.axes[0] = 0.0;
            joy_msg.axes[1] = 0.0;
            joy_msg.buttons[0] = 0;
            joy_msg.buttons[1] = 0;
        }

        joy_pub_->publish(joy_msg);
    }

    rclcpp::Subscription<std_msgs::msg::Int32MultiArray>::SharedPtr ibus_sub_;
    rclcpp::Publisher<sensor_msgs::msg::Joy>::SharedPtr joy_pub_;
};

int main(int argc, char * argv[])
{
    rclcpp::init(argc, argv);
    rclcpp::spin(std::make_shared<FlySkyNode>());
    rclcpp::shutdown();
    return 0;
}
