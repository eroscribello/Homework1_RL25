#include <chrono>
#include <functional>
#include <memory>
#include <string>
#include <array>
#include <vector>

#include "rclcpp/rclcpp.hpp"
#include "std_msgs/msg/float64_multi_array.hpp"
#include "sensor_msgs/msg/joint_state.hpp"

#include "trajectory_msgs/msg/joint_trajectory.hpp"
#include "trajectory_msgs/msg/joint_trajectory_point.hpp"


using namespace std::chrono_literals;
using std::placeholders::_1;

#define N_joints 4
#define DEBUG 0

class ArmControllerNode : public rclcpp::Node
{
  public:
    ArmControllerNode()
    : Node("ArmControllerNode")
    {
    
    this->declare_parameter<std::string>("control_mode", "position");
    control_mode_ = this->get_parameter("control_mode").as_string();
	
	 const std::vector<double> default_velocities_(N_joints, 0.0);
	 this->declare_parameter<std::vector<double>>("velocities", default_velocities_);
    velocities_input_ = this->get_parameter("velocities").as_double_array();
    // Sanity check: se la dimensione è errata, ripristina il default
	 if (velocities_input_.size() != N_joints) {
  		RCLCPP_WARN(this->get_logger(), "Parametro 'velocities' ha size=%zu (atteso %d). Uso il default.", velocities_input_.size(), N_joints);
  		velocities_input_ = default_velocities_;
  		}
	if(control_mode_!="position" && control_mode_!="trajectory"){
		RCLCPP_INFO(this->get_logger(), "You wrote it wrong: You can only select position or trajectory");
		RCLCPP_INFO(this->get_logger(), "Position controller automatically selected");
		control_mode_="position";
			
	}
    RCLCPP_INFO(this->get_logger(), "Control mode: %s", control_mode_.c_str());

    
      position_subscription_ = this->create_subscription<sensor_msgs::msg::JointState>(
      "joint_states",
      rclcpp::QoS(10),  // same as publisher
      std::bind(&ArmControllerNode::getPositionsCallback, this, _1));
      
      if(control_mode_=="position"){
      	pos_publisher_ = this->create_publisher<std_msgs::msg::Float64MultiArray>("position_controller/commands",10);
      }else if(control_mode_=="trajectory"){
      	traj_publisher_ = this->create_publisher<trajectory_msgs::msg::JointTrajectory>(
        "joint_trajectory_controller/joint_trajectory", 10); //Ho rimosso lo slash da /joint_traj...etc...
      }
   
      timer_ = this->create_wall_timer(
      500ms, std::bind(&ArmControllerNode::timer_callback, this));
    
    }

  private:
    void getPositionsCallback(sensor_msgs::msg::JointState::ConstSharedPtr msg) { 
    																												// La modifica è stata eseguita perché prima rendavamo costante solo il puntatore a msg, adesso invece rendiamo costante proprio la variabile puntata da msg
      if (msg->position.size() < N_joints) return;  
      
      for(int i = 0; i < N_joints; i++) {
        present_positions_[i] = msg->position[i];
        joint_time_ = msg->header.stamp; //prendo il tempo letto dai joint_states
        }
        
      joint_positions_obtained_ = true;
       
    if(DEBUG){
       RCLCPP_INFO(this->get_logger(), "DESCRIPTION RECEIVED");
       RCLCPP_INFO(this->get_logger(), "Act: [%f %f %f %f]", present_positions_[0],present_positions_[1],present_positions_[2],present_positions_[3]);
    }
  } 
  
  void timer_callback()
    {
      if (!joint_positions_obtained_) {
    		RCLCPP_INFO_ONCE(this->get_logger(), "In attesa del primo JointState...");
    		return;
  		}
      
      
      std::array<double, N_joints> target_;
      switch (num_traj_){
      case 0: target_ = {1, 0, 0, 0}; break;
      case 1: target_ = {1, 1, 0, 0}; break;
      case 2: target_ = {1, 1, 1, 0}; break;
      case 3: target_ = {1, 1, 1, 1}; break;
      default: target_ = {0, 0, 0, 0}; break;
      }


      bool cond_ = true; 
      int cont_ = 0;
      double error_band_ = 0.03;
      while(cond_  && cont_ < N_joints){
          const double p_ = present_positions_[cont_];
    		 const double t_ = target_[cont_]; 
      	if (p_ < t_ - error_band_ || p_ > t_ + error_band_)	cond_ = false;
      	cont_++;
      }
      if(cond_ && num_traj_< 5) ++num_traj_ ;
      
      
      
      if(control_mode_=="position"){
      	std_msgs::msg::Float64MultiArray msg_pos;
      	msg_pos.layout.data_offset=0;
      	msg_pos.data={target_[0],target_[1],target_[2],target_[3]};
      	RCLCPP_INFO_THROTTLE(get_logger(), *get_clock(), 1000, "[POSITION]");
      	RCLCPP_INFO_THROTTLE(get_logger(), *get_clock(), 1000,"Des:[%f %f %f %f] Act[%f %f %f %f]",	   msg_pos.data[0],msg_pos.data[1],msg_pos.data[2],msg_pos.data[3],present_positions_[0],present_positions_[1],present_positions_[2],present_positions_[3]);
      	pos_publisher_->publish(msg_pos);
      }
      else if(control_mode_=="trajectory"){
      	auto msg_trj = trajectory_msgs::msg::JointTrajectory();
      	msg_trj.header.stamp = joint_time_;//this->now();
         msg_trj.joint_names = {"j0", "j1", "j2", "j3"};
      	trajectory_msgs::msg::JointTrajectoryPoint point;
      	point.positions = { target_[0], target_[1], target_[2], target_[3] };
      	point.velocities = velocities_input_;
      	point.time_from_start.sec = 1;
      	point.time_from_start.nanosec = 0;

      	msg_trj.points.push_back(point);
      	traj_publisher_->publish(msg_trj);
      	RCLCPP_INFO_THROTTLE(get_logger(), *get_clock(), 1000, "[TRAJECTORY]");
      	RCLCPP_INFO_THROTTLE(get_logger(), *get_clock(), 1000, "Des:[%f %f %f %f] Act[%f %f %f %f]", target_[0],target_[1],target_[2],target_[3],present_positions_[0],present_positions_[1],present_positions_[2],present_positions_[3]);
      }
     
      
    }

//Class members
	 std::vector<double> velocities_input_;
    rclcpp::TimerBase::SharedPtr timer_;
    bool joint_positions_obtained_ = false;
    rclcpp::Publisher<std_msgs::msg::Float64MultiArray>::SharedPtr pos_publisher_;
    rclcpp::Publisher<trajectory_msgs::msg::JointTrajectory>::SharedPtr traj_publisher_;
    rclcpp::Publisher<sensor_msgs::msg::JointState>::SharedPtr trajectory_state_publisher_;
    rclcpp::Subscription<sensor_msgs::msg::JointState>::SharedPtr position_subscription_;
    rclcpp::Time joint_time_;
    
  double present_positions_[N_joints];
  
  int num_traj_ = 0;
  
  
  std::string control_mode_;
  
};

int main(int argc, char * argv[])
{
  rclcpp::init(argc, argv);
  rclcpp::spin(std::make_shared<ArmControllerNode>());
  rclcpp::shutdown();
  return 0;
}

