cmake_minimum_required(VERSION 3.8)
project(turtlesim_catch_them_all)

if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# find dependencies
find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(turtlesim REQUIRED)
find_package(geometry_msgs REQUIRED)
find_package(my_robot_interfaces REQUIRED) 

add_executable(spawn_turtle_client src/spawn_turtle_client.cpp)
ament_target_dependencies(spawn_turtle_client rclcpp turtlesim my_robot_interfaces)


install(TARGETS
  spawn_turtle_client
  
  DESTINATION lib/${PROJECT_NAME}
)


ament_package()
