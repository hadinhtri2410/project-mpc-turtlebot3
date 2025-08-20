#include <rclcpp/rclcpp.hpp>
#include <nmcp_navigation.hpp>

int main(int argc, char** argv)
{
  rclcpp::init(argc, argv);
  auto node = std::make_shared<MPCControllerROS>();  // your ROS 2 node
  rclcpp::spin(node);                                 // run callbacks/timer
  rclcpp::shutdown();
  return 0;
}
