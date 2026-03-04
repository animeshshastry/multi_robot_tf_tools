#include <rclcpp/rclcpp.hpp>
#include <geometry_msgs/msg/transform_stamped.hpp>
#include <tf2_msgs/msg/tf_message.hpp>
#include <map>
#include <iostream>
#include <sstream> 
#include <algorithm> // std::transform
#include <iterator>  // std::back_inserter
#include <tf2_eigen/tf2_eigen.hpp>
#include <regex>

using namespace std::chrono_literals;
using std::placeholders::_1;
const std::regex rgx("robot([0-9]+)_map");

std::string& trim( std::string& s, char c, bool reverse = false )
{
  return reverse
    ? s.erase( s.find_last_not_of( c ) + 1 )
    : s.erase( 0, s.find_first_not_of( c ) );
}

namespace MultirobotTFTools
{

  /* class Tf2BroadcasterExample //{ */
  class MapTFController : public rclcpp::Node
  {
  public:
    MapTFController(rclcpp::NodeOptions options) : Node("tf_relay", options.start_parameter_event_publisher(false).start_parameter_services(false))
    {
      auto ns = std::string(get_namespace());
      declare_parameter("robot_id", -1);
      get_parameter("robot_id", robot_id_);
      if (robot_id_ < 0) {
        RCLCPP_WARN(get_logger(), "[MapTFController] No robot id set, map root will default to robot 0");
        robot_id_ = 0;
      }
      std::stringstream refTopic;
      refTopic << "/r" << robot_id_ << "/cslam/reference_frames";

      auto qos = rclcpp::QoS(10).reliable();
      reference_frame_sub_ = create_subscription<geometry_msgs::msg::TransformStamped>(refTopic.str(), rclcpp::QoS(1).transient_local(), std::bind(&MapTFController::map_tf_callback, this, _1));
      frontend_tf_pub_ = create_publisher<tf2_msgs::msg::TFMessage>("/tf", qos);
      backend_tf_pub_ = create_publisher<tf2_msgs::msg::TFMessage>("/_tf", qos);
      tf_timer_ = create_wall_timer(0.5s, std::bind(&MapTFController::timer_callback, this));
      RCLCPP_INFO(get_logger(), "[MapController]: initialized");
    }

    private:
      int robot_id_;
      bool has_tf = false;
      geometry_msgs::msg::TransformStamped adjusted_map;
      geometry_msgs::msg::TransformStamped ground_truth;

      rclcpp::Subscription<geometry_msgs::msg::TransformStamped>::SharedPtr reference_frame_sub_;
      rclcpp::TimerBase::SharedPtr tf_timer_;
      rclcpp::Publisher<tf2_msgs::msg::TFMessage>::SharedPtr backend_tf_pub_;
      rclcpp::Publisher<tf2_msgs::msg::TFMessage>::SharedPtr frontend_tf_pub_;

      void map_tf_callback(const std::shared_ptr<geometry_msgs::msg::TransformStamped> tf_msg) {
        //If we are the orgin, then don't do anything
        if (tf_msg->child_frame_id == tf_msg->header.frame_id) return;
        std::smatch matches;

        if(std::regex_search(tf_msg->header.frame_id, matches, rgx)) {
          has_tf = true;
          auto orginRobot = matches.str(1);
          //Otherwise, adjust our internal TF tree so we are, but push out the original order to the backend
          ground_truth = *tf_msg;
          auto rev_mat = tf2::transformToEigen(tf_msg->transform).inverse();
          adjusted_map = tf2::eigenToTransform(rev_mat);
          adjusted_map.header.frame_id = std::string("r") + std::to_string(robot_id_) + "/map";
          adjusted_map.child_frame_id = std::string("r") + orginRobot + "/map";

          ground_truth.header.frame_id = adjusted_map.child_frame_id;
          ground_truth.child_frame_id = adjusted_map.header.frame_id;
        }

      };

      void timer_callback() {
        if (!has_tf) return;
        
        auto internal = tf2_msgs::msg::TFMessage();
        internal.transforms.push_back(adjusted_map);
        internal.transforms.front().header.stamp = get_clock()->now();
        frontend_tf_pub_->publish(internal);

        auto external = tf2_msgs::msg::TFMessage();
        external.transforms.push_back(ground_truth);
        external.transforms.front().header.stamp = get_clock()->now();
        backend_tf_pub_->publish(external);
      }

  };

}  // namespace MultirobotTFTools

#include <rclcpp_components/register_node_macro.hpp>
RCLCPP_COMPONENTS_REGISTER_NODE(MultirobotTFTools::MapTFController)