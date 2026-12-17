#include "rclcpp/rclcpp.hpp"
#include "turtlesim/msg/pose.hpp"
using namespace std::placeholders;
using namespace std::chrono_literals;

class TurtleControlerNode : public rclcpp::Node //name
{
public:
    TurtleControlerNode() : Node("turtle_controller") //name
    {
    }

private:

};

int main(int argc, char **argv)
{
    rclcpp::init(argc, argv);
    auto node = std::make_shared<TurtleControlerNode>(); //name
    rclcpp::spin(node);
    rclcpp::shutdown();
    return 0;
}