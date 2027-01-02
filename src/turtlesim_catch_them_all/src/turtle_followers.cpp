#include "rclcpp/rclcpp.hpp"
#include "turtlesim/msg/pose.hpp"
#include "turtlesim/srv/spawn.hpp"
#include "math.h"
#include "geometry_msgs/msg/twist.hpp"
#include "turtlesim/srv/kill.hpp"
#include "my_robot_interfaces/srv/population_change.hpp"

using namespace std::placeholders;
using namespace std::chrono_literals;

class TurtleFollowersNode : public rclcpp::Node //name
{
public:
    TurtleFollowersNode() : Node("turtle_followers") //name
    {
            this->declare_parameter("distance_between", 1.0);
            
            this->declare_parameter("konwoj", false);

            server_followers_population = this->create_service<
    my_robot_interfaces::srv::PopulationChange>(
    "population_change",
    std::bind(&TurtleFollowersNode::callbackChangePop,
              this, _1, _2));
            client_killer = this -> create_client<turtlesim::srv::Kill>("kill");  // nazwa serwisu

            subscriber_ = this->create_subscription<turtlesim::msg::Pose>( 
            "turtle1/pose", 10,                                                       
            std::bind(&TurtleFollowersNode::callbackTrutle1Pose, this, std::placeholders::_1));  
            client_ = this -> create_client<turtlesim::srv::Spawn>("spawn"); // nazwa serwisu

            timer_ = this->create_wall_timer(
            50ms,
            std::bind(&TurtleFollowersNode::controlPosition, this));

            
            createSubscribersAndPublishers(followers_quantity);
    }




        void callKill(std::string name)
    {
        while (!client_killer -> wait_for_service(1s))
     {
        RCLCPP_WARN(this->get_logger(), "Waiting for server ...");
     }

     auto request = std::make_shared<turtlesim::srv::Kill::Request>();
     request ->name = name;


     client_killer->async_send_request(request, std::bind(&TurtleFollowersNode::callbackCallKill, this, _1));
    }


    void createSubscribersAndPublishers(int N)
    {
            for(int i = subscriber_followers.size(); i<N; ++i)
           {
               
                    
            auto pub = this->create_publisher<geometry_msgs::msg::Twist>("FOLLOWER" + std::to_string(i) + "/cmd_vel", 10);
                        
                        publisher_followers.push_back(pub);
                
                    
            auto sub = this->create_subscription<turtlesim::msg::Pose>(
            "FOLLOWER" + std::to_string(i) + "/pose", 10,
            [this, i](const turtlesim::msg::Pose::SharedPtr msg)
            {
                callbackFOLLOWERPose(msg, i);
            });  // wersja z uzyciem bind tutaj nie dziala
                        subscriber_followers.push_back(sub);

            follower_turtle.push_back(turtlesim::msg::Pose());
            pose_received_2.push_back(false);
           } 
            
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

     client_->async_send_request(request, std::bind(&TurtleFollowersNode::callbackCallSpawn, this, _1));
    }

    void velcontrol(float masterX, float masterY, float followerX, float followerY, float followerTheta, int i)
    {
        blad = (atan2(masterY - followerY, masterX - followerX) - followerTheta);
        auto msg = geometry_msgs::msg::Twist();
        d = sqrt(pow(masterX - followerX,2) + pow(masterY - followerY,2));
        if(abs(blad) > 0.2)
        {if(blad < -pi) { blad = blad + 2.0*pi;}
        if(blad > pi) { blad = blad - 2.0*pi;}
        if(blad > 0) {msg.angular.z = 3.0 * (float)blad;}
        else {msg.angular.z = -3.0 * abs((float)blad);}}
        else { { msg.angular.z = 0;}}

        if (d > (double)distance_between)
        {
            msg.linear.x = (d - distance_between) * 2.0;
        }
        else { msg.linear.x = 0;}


            publisher_followers[i] -> publish(msg);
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

    void callbackFOLLOWERPose(const turtlesim::msg::Pose::SharedPtr msg, int i)
    {

        follower_turtle[i] = *msg;
        pose_received_2[i] = true;

    }
          

        void callbackCallSpawn(rclcpp::Client<turtlesim::srv::Spawn>::SharedFuture future) 
    {
        auto response = future.get();
    }

    void controlPosition()
    {
        distance_between = this->get_parameter("distance_between").as_double(); 
        konwoj = this->get_parameter("konwoj").as_bool();

        if(index_ < followers_quantity && pose_received_)
        {   

            if(konwoj && index_>0)
            {
                if(!pose_received_2[index_ - 1]){return;}

                callSpawn(follower_turtle[index_-1].x,follower_turtle[index_-1].y,
                                                             follower_turtle[index_-1].theta, "FOLLOWER" + std::to_string(index_));
            }
            else
            {callSpawn(master_turtle.x, master_turtle.y, master_turtle.theta, "FOLLOWER" + std::to_string(index_));    
            }
            index_++;
        }
        if(pose_received_ && allTrueFast(pose_received_2) && !follower_turtle.empty())
        {
            if(!konwoj)
        {for(size_t i = 0; i<follower_turtle.size(); ++i)
                {velcontrol(master_turtle.x, master_turtle.y, follower_turtle[i].x, follower_turtle[i].y, follower_turtle[i].theta, i);}}
            else
            {
                if(follower_turtle.size() > 1)
                {
                    for(size_t i = 1; i<follower_turtle.size(); ++i)
                {velcontrol(follower_turtle[i-1].x,follower_turtle[i-1].y, follower_turtle[i].x, follower_turtle[i].y, follower_turtle[i].theta, i);}
                }velcontrol(master_turtle.x, master_turtle.y, follower_turtle[0].x, follower_turtle[0].y, follower_turtle[0].theta, 0);
            }
        }
    }

         void callbackCallKill(rclcpp::Client<turtlesim::srv::Kill>::SharedFuture future) 
    {

        auto response = future.get();

    }

    bool allTrueFast(const std::vector<bool>& vec) {
        for (bool v : vec) {
            if (!v) return false;
        }
        return true;
    }

void callbackChangePop(const my_robot_interfaces::srv::PopulationChange::Request::SharedPtr request, const my_robot_interfaces::srv::PopulationChange::Response::SharedPtr response)
{
    response->success = false;
    int pop = request->followers;

    if(pop < 0)
        return;

    // Zmniejszanie populacji
    if(pop < followers_quantity)
    {
        for(int i = followers_quantity - 1; i >= pop; --i)
        {
            if(i < index_)
            {
                callKill("FOLLOWER" + std::to_string(i));
            }

            follower_turtle.pop_back();
            publisher_followers.pop_back();
            subscriber_followers.pop_back();
            pose_received_2.pop_back();
        }

        if(index_ > pop)
        {
            index_ = pop;
        }
    }

    // Zwiększanie populacji
    else if(pop > followers_quantity)
    {
        createSubscribersAndPublishers(pop);
    }

    followers_quantity = pop;
    response->success = true;
}


    
    
    
    int index_ = 0;
    turtlesim::msg::Pose master_turtle;
    std::vector<turtlesim::msg::Pose> follower_turtle;
    rclcpp::Subscription<turtlesim::msg::Pose>::SharedPtr subscriber_;
    std::vector<rclcpp::Subscription<turtlesim::msg::Pose>::SharedPtr> subscriber_followers;
    bool pose_received_ = false;
    std::vector<bool> pose_received_2;
    rclcpp::Client<turtlesim::srv::Spawn>::SharedPtr client_;   
    rclcpp::TimerBase::SharedPtr timer_; 
    float pi = 4.0*atan(1.0);
    float blad;
    float d;
    std::vector<rclcpp::Publisher<geometry_msgs::msg::Twist>::SharedPtr> publisher_followers;
    double distance_between;
    bool konwoj;
    int followers_quantity = 3;
    rclcpp::Service<my_robot_interfaces::srv::PopulationChange>::SharedPtr server_followers_population;
    rclcpp::Client<turtlesim::srv::Kill>::SharedPtr client_killer;
};

int main(int argc, char **argv)
{
    rclcpp::init(argc, argv);
    auto node = std::make_shared<TurtleFollowersNode>(); //name
    rclcpp::spin(node);
    rclcpp::shutdown();
    return 0;
}