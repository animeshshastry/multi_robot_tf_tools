#include <rclcpp/rclcpp.hpp>
#include <geometry_msgs/msg/transform_stamped.hpp>
#include <tf2_msgs/msg/tf_message.hpp>
#include <map>
#include <iostream>
#include <sstream> 
#include <algorithm> // std::transform
#include <iterator>  // std::back_inserter

using namespace std::chrono_literals;
using std::placeholders::_1;

std::string& trim( std::string& s, char c, bool reverse = false )
{
  return reverse
    ? s.erase( s.find_last_not_of( c ) + 1 )
    : s.erase( 0, s.find_first_not_of( c ) );
}

namespace MultirobotTFTools
{

  /* class Tf2BroadcasterExample //{ */
  class TFRelay : public rclcpp::Node
  {
  public:
    TFRelay(rclcpp::NodeOptions options) : Node("tf_relay", options.start_parameter_event_publisher(false).start_parameter_services(false))
    {
      auto ns = std::string(get_namespace());
      ns = trim(trim(ns, '/'), '/', true).append("/");
      declare_parameter("tf_prefix", ns);
      get_parameter("tf_prefix", tf_prefix_);
      RCLCPP_INFO(get_logger(), "TF Prefix: %s", tf_prefix_.c_str());
      auto qos = rclcpp::QoS(50).reliable();
      
      backend_tf_sub_ = create_subscription<tf2_msgs::msg::TFMessage>("/_tf", qos, std::bind(&TFRelay::backend_tf_callback, this, _1));
      frontend_tf_pub_ = create_publisher<tf2_msgs::msg::TFMessage>("/tf", qos);

      if (tf_prefix_.length() > 1) {
          frontend_tf_sub_ = create_subscription<tf2_msgs::msg::TFMessage>("/tf", qos, std::bind(&TFRelay::frontend_tf_callback, this, _1));
          backend_tf_pub_ = create_publisher<tf2_msgs::msg::TFMessage>("/_tf", qos);
      }

      RCLCPP_INFO(get_logger(), "[TFRelay]: initialized");
    }

  private:
    std::string tf_prefix_;

    rclcpp::Subscription<tf2_msgs::msg::TFMessage>::SharedPtr backend_tf_sub_;
    rclcpp::Subscription<tf2_msgs::msg::TFMessage>::SharedPtr frontend_tf_sub_;

    rclcpp::Publisher<tf2_msgs::msg::TFMessage>::SharedPtr backend_tf_pub_;
    rclcpp::Publisher<tf2_msgs::msg::TFMessage>::SharedPtr frontend_tf_pub_;

    void backend_tf_callback(std::unique_ptr<tf2_msgs::msg::TFMessage> tf_msg) {
      if (!tf_msg->transforms.size())
        return;
      //If we have a prefix - only allow TFs not published about us to be relayed
      if (tf_prefix_.length() > 1 && tf_msg->transforms.front().child_frame_id.rfind(tf_prefix_, 0) == 0)
        return;
      
      frontend_tf_pub_->publish(std::move(tf_msg));
    };

    void frontend_tf_callback(std::unique_ptr<tf2_msgs::msg::TFMessage> tf_msg) {
      if (!tf_msg->transforms.size())
        return;
      //Only push out TFs that we create
      if (tf_msg->transforms.front().header.frame_id.rfind(tf_prefix_, 0) != 0 || tf_msg->transforms.front().child_frame_id.rfind(tf_prefix_, 0) != 0)
        return;
      
      backend_tf_pub_->publish(std::move(tf_msg));
    };
  };

}  // namespace MultirobotTFTools

#include <rclcpp_components/register_node_macro.hpp>
RCLCPP_COMPONENTS_REGISTER_NODE(MultirobotTFTools::TFRelay)