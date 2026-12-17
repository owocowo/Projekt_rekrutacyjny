#include "rclcpp/rclcpp.hpp"
#include "turtlesim/srv/spawn.hpp"
#include "turtlesim/srv/kill.hpp"
#include "my_robot_interfaces/msg/turtle.hpp"
#include "my_robot_interfaces/msg/turtle_array.hpp"
#include "my_robot_interfaces/srv/catch_turtle.hpp"
using namespace std::placeholders;
using namespace std::chrono_literals;

#include <cstdlib>
#include <iostream>

class SpawnTurtleClientNode : public rclcpp::Node
{
public:
    SpawnTurtleClientNode() : Node("spawn_turtle_client")
    {
        server_ = this->create_service<my_robot_interfaces::srv::CatchTurtle>("catch_turtle", // add two ints - nazwa serwisu
                                                                 std::bind(&SpawnTurtleClientNode::callbackCatchTurtle, this,_1,_2 ));
    
        client_killer = this -> create_client<turtlesim::srv::Kill>("kill"); // dajemy nazwe serwisu



        posePublisher_ = this->create_publisher<my_robot_interfaces::msg::TurtleArray>("alive_turtles", 10);
        client_ = this -> create_client<turtlesim::srv::Spawn>("spawn"); // dajemy nazwe serwisu
        timer_ = this->create_wall_timer(1s, std::bind(&SpawnTurtleClientNode::SpawnTimerCallback, this));

    }
    

      void callSpawn(float x, float y)
    {
        while (!client_ -> wait_for_service(1s))
     {
        RCLCPP_WARN(this->get_logger(), "Waiting for server ...");
     }

     auto request = std::make_shared<turtlesim::srv::Spawn::Request>();
     request ->x = x;
     request ->y = y;

     client_->async_send_request(request, std::bind(&SpawnTurtleClientNode::callbackCallSpawn, this, _1));
    }

    void callKill(std::string name)
    {
        while (!client_ -> wait_for_service(1s))
     {
        RCLCPP_WARN(this->get_logger(), "Waiting for server ...");
     }

     auto request = std::make_shared<turtlesim::srv::Kill::Request>();
     request ->name = name;


     client_killer->async_send_request(request, std::bind(&SpawnTurtleClientNode::callbackCallKill, this, _1));
    }


private:
    void callbackCallSpawn(rclcpp::Client<turtlesim::srv::Spawn>::SharedFuture future) 
    {

        auto response = future.get();
        auto data = my_robot_interfaces::msg::Turtle();
        auto msg = my_robot_interfaces::msg::TurtleArray();
        RCLCPP_INFO(this->get_logger(), "%s just spawned",response->name.c_str());
        data.name = response ->name;
        data.x = rand_x; 
        data.y = rand_y; 

        alive_turtles.push_back(data);  

        msg.turtles = alive_turtles;

        posePublisher_->publish(msg);
        
    }

    void SpawnTimerCallback()
    {
        counter_++;


        std::srand(time(NULL));
        rand_x = std::rand()%11 + static_cast<double>(std::rand()) /RAND_MAX;
        rand_y = std::rand()%11 + static_cast<double>(std::rand()) /RAND_MAX; 
        if (counter_%3 == 0)
        {
            callSpawn(rand_x, rand_y);
        }
    

    }
    void callbackCatchTurtle(const my_robot_interfaces::srv::CatchTurtle::Request::SharedPtr request, const my_robot_interfaces::srv::CatchTurtle::Response::SharedPtr response)
    {
        response->success = false;
        std::string turtlename = request->name;
        for(int i = 0 ; i<alive_turtles.size();i++)
        {
            if(turtlename == alive_turtles[i].name)
            {
                RCLCPP_INFO(this->get_logger(), "Looks like %s got caught",turtlename.c_str());

                alive_turtles.erase(alive_turtles.begin() + i);
                callKill(turtlename);
                response->success = true;
                break;
            }
        }

    }
     void callbackCallKill(rclcpp::Client<turtlesim::srv::Kill>::SharedFuture future) 
    {

        auto response = future.get();

    }

    float rand_x, rand_y;
    int counter_=0;
     
    rclcpp::TimerBase::SharedPtr timer_;
    rclcpp::Publisher<my_robot_interfaces::msg::TurtleArray>::SharedPtr posePublisher_;
    rclcpp::Client<turtlesim::srv::Spawn>::SharedPtr client_;
    rclcpp::Client<turtlesim::srv::Kill>::SharedPtr client_killer;
    std::vector<my_robot_interfaces::msg::Turtle> alive_turtles;
    rclcpp:: Service<my_robot_interfaces::srv::CatchTurtle>::SharedPtr server_;

};

int main(int argc, char **argv)
{
    rclcpp::init(argc, argv);
    auto node = std::make_shared<SpawnTurtleClientNode>();
    rclcpp::spin(node);
    rclcpp::shutdown();
    return 0;
}