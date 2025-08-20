#include <nmcp_navigation.hpp>
#include<cmath>
#include<tf2/LinearMath/Quaternion.h>
#include<tf2/LinearMath/Matrix3x3.h>

using namespace std::chrono_literals;
MPCControllerROS::MPCControllerROS() : rclcpp::Node("mpc_controller"),
is_goal_set(false),publish_rate(60.0),roll(0.0),pitch(0.0),yaw(0.0)
//NMPCControllerROS::NMPCControllerROS()
{
  publish_rate = this->declare_parameter<double>("publish_rate", 60.0);
  control_pub_ = this->create_publisher<geometry_msgs::msg::Twist>("/cmd_vel", 10);
  goal_sub_ = this->create_subcription<geometry_msgs::msg::PoseStamped>("/move_base_simple/goal",10,
                                      std::bind(&MPCControllerROS::setGoal, this, std::placeholders::_1));
  loc_sub_ = this->create_subcription<geometry_msgs::msg::PoseWithCovarianceStamped>
  ("amcl_pose",10,std::bind(&MPCControllerROS::setCurrentStateLoc, this, std::placeholders::_1));
                                                                        
  
  nmpc_.setUp();
  x_ref = {0.0, 0.0, 0.0};
  u_ref = {0.0, 0.0};
  nmpc_.setReference(x_ref, u_ref); 

}
  auto period = std::chrono::duration<double>(1.0 / std::max(1e-3, publish_rate_));
  timer_ = this->create_wall_timer(
      std::chrono::duration_cast<std::chrono::nanoseconds>(period),
      std::bind(&NMPCControllerROS::tick, this));

void NMPCControllerROS::setGoal(const geometry_msgs::PoseStamped::SharedPtr& msg)
{
  // tf2 transform from map to base_footprint
  //geometry_msgs::TransformStamped transform_stamped = tf_buffer.lookupTransform("base_footprint", "map", ros::Time(0));
  //geometry_msgs::PointStamped point_in_base_footprint;
  //tf2::doTransform(msg, point_in_base_footprint, transform_stamped);

  // convert quaternion to roll pitch yaw
  tf2::Quaternion q(msg->pose.orientation.x, msg->pose.orientation.y, msg->pose.orientation.z, msg->pose.orientation.w);
  //tf::Quaternion q(point_in_base_footprint.pose.orientation.x, point_in_base_footprint.pose.orientation.y, point_in_base_footprint.pose.orientation.z, point_in_base_footprint.pose.orientation.w);
  tf2::Matrix3x3 m(q);
  m.getRPY(roll_, pitch_, yaw_);

  // ROS info goal
  ROS_INFO("Goal: x: %f, y: %f, theta: %f", msg->pose.position.x, msg->pose.position.y, yaw_);
  x_ref = {msg->pose.position.x, msg->pose.position.y, yaw_};
  u_ref = {0.0, 0.0};
  nmpc_.setReference(x_ref, u_ref);
  is_goal_set = true;
}

void NMPCControllerROS::controlLoop()
{
    // @TODO: Get most rescen state from odom
    u_opt = nmpc_.solve(x0);

    //ROS_INFO("Control opt: v: %f, w: %f", u_opt[0], u_opt[1]);
    geometry_msgs::Twist cmd_vel;
    cmd_vel.linear.x = u_opt[0];
    cmd_vel.linear.y = 0.0;
    cmd_vel.linear.z = 0.0;
    cmd_vel.angular.z = u_opt[1];
    control_pub_.publish(cmd_vel); 
}

void MPCControllerRos::tick(){
  if(!is_goal_set || x0.empty()){
    control_pub->publish(geometry_msgs::msg::Twist());
    return;
  }
  const double dx = x0[0] - x_ref[0];
  const double dy = x0[1] - x_ref[1];
  const double dz = x0[2] - x_ref[2];
  const double dist = std::sqrt(dx*dx + dy*dy + dz*dz);
  if (dist<0.1){
    RCLCPP_INFO_THROTTLE(get_logger(), *get_clock(), 2000, "GOAL Reached");
    control_pub->publish(geometry_msgs::msg::Twist());
    is_goal_set = false;
    return;
  }
  controlLoop();
}

void MPCControllerROs::run(){
  rclcpp::spin(shared_from_this());
}

void NMPCControllerROS::setCurrentStateLoc(const geometry_msgs::PoseWithCovarianceStamped::SharedPtr& msg)
{
  const auto& p = msg->pose.pose.position;
  const auto& q = msg->pose.pose.orientation;
  tf2::Quaternion quat(q.x, q.y, q.z, q.w);
  tf2::Matrix3x3(quat).getRPY(roll, pitch, yaw);
  x0 = {p.x, p.y, yaw};

  // ros info current state
  //ROS_INFO("Current state: x: %f, y: %f, theta: %f", msg->pose.pose.position.x, msg->pose.pose.position.y, yaw_);
}
