#include "rclcpp/rclcpp.hpp"
#include "turtlesim/msg/pose.hpp"
#include "turtlesim/srv/spawn.hpp"
#include "math.h"
#include "geometry_msgs/msg/twist.hpp"

using namespace std::placeholders;
using namespace std::chrono_literals;

class TurtleFollowerNode : public rclcpp::Node //name
{
public:
    TurtleFollowerNode() : Node("turtle_follower") //name
    {
            subscriber_ = this->create_subscription<turtlesim::msg::Pose>( 
            "turtle1/pose", 10,                                                       
            std::bind(&TurtleFollowerNode::callbackTrutle1Pose, this, std::placeholders::_1));  
            client_ = this -> create_client<turtlesim::srv::Spawn>("spawn"); // nazwa serwisu

            timer_ = this->create_wall_timer(
            50ms,
            std::bind(&TurtleFollowerNode::controlPosition, this));

                subscriber_follower = this->create_subscription<turtlesim::msg::Pose>( 
            "FOLLOWER/pose", 10,                                                       
            std::bind(&TurtleFollowerNode::callbackFOLLOWERPose, this, std::placeholders::_1));  
            publisher_follower = this->create_publisher<geometry_msgs::msg::Twist>("FOLLOWER/cmd_vel", 10);


    }

    void callSpawn(float x, float y, float theta, std::string name)
    {
        while (!client_ -> wait_for_service(1s))
     {
        RCLCPP_WARN(this->get_logger(), "Waiting for server ...");
     }

     auto request = std::make_shared<turtlesim::srv::Spawn::Request>();
     request ->x = x;
     request ->y = y;
     request ->name = name;
     request ->theta = theta;

     client_->async_send_request(request, std::bind(&TurtleFollowerNode::callbackCallSpawn, this, _1));
    }

    void velcontrol(float masterX, float masterY, float followerX, float followerY, float followerTheta)
    {
        blad = (atan2(masterY - followerY, masterX - followerX) - followerTheta);
        auto msg = geometry_msgs::msg::Twist();
        d = sqrt(pow(masterX - followerX,2) + pow(masterY - followerY,2));
        if(abs(blad) > 0.2)
{        if(blad < -pi) { blad = blad + 2.0*pi;}
        if(blad > pi) { blad = blad - 2.0*pi;}
        if(blad > 0) {msg.angular.z = 3.0 * (float)blad;}
        else {msg.angular.z = -3.0 * abs((float)blad);}}
        else { { msg.angular.z = 0;}}

        if (d > distance_between)
        {
            msg.linear.x = d * 2.0;
        }
        else { msg.linear.x = 0;}

        publisher_follower -> publish(msg);
    }


private:
        void callbackTrutle1Pose(const turtlesim::msg::Pose::SharedPtr msg) 
                                                                                 
    {
        auto data = turtlesim::msg::Pose();
        data.x = msg->x;
        data.y = msg->y;
        data.theta = msg->theta;
        master_turtle = data;
        pose_received_ = true;
    }

    void callbackFOLLOWERPose(const turtlesim::msg::Pose::SharedPtr msg)
    {
        auto data = turtlesim::msg::Pose();
        data.x = msg->x;
        data.y = msg->y;
        data.theta = msg->theta;
        follower_turtle = data;
        pose_received_2 = true;
    }
          

        void callbackCallSpawn(rclcpp::Client<turtlesim::srv::Spawn>::SharedFuture future) 
    {
        auto response = future.get();
    }

    void controlPosition()
    {
        if(X == 0 && pose_received_)
        {
            callSpawn(master_turtle.x, master_turtle.y, master_turtle.theta, "FOLLOWER");
            X = 1;
        }
        if(X == 1 && pose_received_2)
        {
            velcontrol(master_turtle.x, master_turtle.y, follower_turtle.x, follower_turtle.y, follower_turtle.theta);
        }
    }
    int X = 0;
    turtlesim::msg::Pose master_turtle;
    turtlesim::msg::Pose follower_turtle;
    rclcpp::Subscription<turtlesim::msg::Pose>::SharedPtr subscriber_;
    rclcpp::Subscription<turtlesim::msg::Pose>::SharedPtr subscriber_follower;
    bool pose_received_ = false;
    bool pose_received_2 = false;
    rclcpp::Client<turtlesim::srv::Spawn>::SharedPtr client_;   
    rclcpp::TimerBase::SharedPtr timer_; 
    float pi = 4.0*atan(1.0);
    float blad;
    float d;
    rclcpp::Publisher<geometry_msgs::msg::Twist>::SharedPtr publisher_follower;
    float distance_between = 0.7;
};

int main(int argc, char **argv)
{
    rclcpp::init(argc, argv);
    auto node = std::make_shared<TurtleFollowerNode>(); //name
    rclcpp::spin(node);
    rclcpp::shutdown();
    return 0;
}