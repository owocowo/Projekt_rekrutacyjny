#include "rclcpp/rclcpp.hpp"
#include "turtlesim/msg/pose.hpp"
#include "geometry_msgs/msg/twist.hpp"
#include <math.h>
#include "my_robot_interfaces/msg/turtle_array.hpp"
#include "my_robot_interfaces/msg/turtle.hpp"
#include "my_robot_interfaces/srv/catch_turtle.hpp"
using namespace std::placeholders;
using namespace std::chrono_literals;


class TurtleControlerNode : public rclcpp::Node //name
{
public:
    TurtleControlerNode() : Node("turtle_controller") //name
    {
                subscriber_ = this->create_subscription<turtlesim::msg::Pose>( 
            "turtle1/pose", 10,                                                       
            std::bind(&TurtleControlerNode::callbackTrutle1Pose, this, std::placeholders::_1));  
            RCLCPP_INFO(this->get_logger(), "controler has been started"); 
            publisher_ = this->create_publisher<geometry_msgs::msg::Twist>("turtle1/cmd_vel", 10);

            timer_ = this->create_wall_timer(
            50ms,
            std::bind(&TurtleControlerNode::controlLoop, this));

            subscriber_alive_turtles = this->create_subscription<my_robot_interfaces::msg::TurtleArray>(
                "alive_turtles", 10,
                std::bind(&TurtleControlerNode::aliveTurtlesCallback, this, std::placeholders::_1)
            );
            client_ = this -> create_client<my_robot_interfaces::srv::CatchTurtle>("catch_turtle"); // dajemy nazwe serwisu
    }

        void callCatchTurtle(std::string turtle_name)
    {
         while (!client_ -> wait_for_service(1s))
     {
        RCLCPP_WARN(this->get_logger(), "Waiting for server ...");
     }
     auto request = std::make_shared<my_robot_interfaces::srv::CatchTurtle::Request>();
     request->name = turtle_name; 

     client_->async_send_request(request, std::bind(&TurtleControlerNode::callbackCallCatch, this, _1));

    }


    void velocityControler(float x_1, float x_2, float y_1, float y_2, float kat, std::string enemy_turtle_name)
    {
        auto msg = geometry_msgs::msg::Twist();
        float kat2 = atan2(y_2 - y_1, x_2 - x_1);
        float blad = kat2 - kat;
        float d = sqrt(pow(x_1 - x_2,2) + pow(y_1-y_2,2));

        if(abs(blad) > 0.2)
        {
            if(blad < -pi)
            {
                blad += 2 * pi;
            }
            if(blad > pi)
            {
                blad += (-2) * pi;
            }
            if(blad > 0)
                msg.angular.z = 2.0 * (float)blad;
            else
                msg.angular.z = -2.0 * abs((float)blad);
        }
        else
        {
            msg.angular.z = 0;
        } 

        if(d > 0.2)
        {
            msg.linear.x = 0.8 * d;
        }
        else 
        {
            msg.linear.x = 0.0; 
            callCatchTurtle(enemy_turtle_name);
        }


        publisher_ -> publish(msg);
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

    void controlLoop()
    {
            if (!pose_received_)
            {
                return;
            }  

            if (!array_received_)
            {
                return;
            } 
            
            closest_turtle = alive_turtles[0];

            for (int i = 0; i < alive_turtles.size(); ++i)
            {
                if( pow(closest_turtle.x - master_turtle.x,2) + pow(closest_turtle.y - master_turtle.y,2) >
                 (pow(alive_turtles[i].x - master_turtle.x,2) + pow(alive_turtles[i].y - master_turtle.y,2)))
                 {
                    closest_turtle = alive_turtles[i];
                 }

            }

        velocityControler(master_turtle.x, closest_turtle.x, master_turtle.y, closest_turtle.y, master_turtle.theta, closest_turtle.name);
     
    }

    void aliveTurtlesCallback(const my_robot_interfaces::msg::TurtleArray::SharedPtr msg)
    {
        alive_turtles = msg->turtles; array_received_ = true;
    }

    void callbackCallCatch(rclcpp::Client<my_robot_interfaces::srv::CatchTurtle>::SharedFuture future)
    {
        auto response = future.get();
    }




    float blad; float pi = 4.0*atan(1.0);
    bool pose_received_ = false;
    bool array_received_ = false;
    rclcpp::TimerBase::SharedPtr timer_;
    rclcpp::Subscription<turtlesim::msg::Pose>::SharedPtr subscriber_;
    rclcpp::Subscription<my_robot_interfaces::msg::TurtleArray>::SharedPtr subscriber_alive_turtles;
    my_robot_interfaces::msg::Turtle enemy_turtle;
    std::vector<my_robot_interfaces::msg::Turtle> alive_turtles;
    my_robot_interfaces::msg::Turtle closest_turtle;
    rclcpp::Publisher<geometry_msgs::msg::Twist>::SharedPtr publisher_;
    turtlesim::msg::Pose master_turtle;

    rclcpp::Client<my_robot_interfaces::srv::CatchTurtle>::SharedPtr client_;

};

int main(int argc, char **argv)
{
    rclcpp::init(argc, argv);
    auto node = std::make_shared<TurtleControlerNode>(); //name
    rclcpp::spin(node);
    rclcpp::shutdown();
    return 0;
}