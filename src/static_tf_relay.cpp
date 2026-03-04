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
  class StaticTFRelay : public rclcpp::Node
  {
  public:
    StaticTFRelay(rclcpp::NodeOptions options) : Node("static_tf_relay", options.start_parameter_event_publisher(false).start_parameter_services(false))
    {
      auto ns = std::string(get_namespace());
      ns = trim(trim(ns, '/'), '/', true).append("/");
      declare_parameter("tf_prefix", ns);
      get_parameter("tf_prefix", tf_prefix_);
      RCLCPP_INFO(get_logger(), "TF Prefix: %s", tf_prefix_.c_str());
      auto qos = rclcpp::QoS(1).keep_last(1).transient_local();
      
      backend_tf_sub_ = create_subscription<tf2_msgs::msg::TFMessage>("/_tf_static", qos, std::bind(&StaticTFRelay::backend_tf_callback, this, _1));
      frontend_tf_pub_ = create_publisher<tf2_msgs::msg::TFMessage>("/tf_static", qos);

      //Only push out TFs if we have a prefix
      if (tf_prefix_.length() > 1) {
        frontend_tf_sub_ = create_subscription<tf2_msgs::msg::TFMessage>("/tf_static", qos, std::bind(&StaticTFRelay::frontend_tf_callback, this, _1));
        backend_tf_pub_ = create_publisher<tf2_msgs::msg::TFMessage>("/_tf_static", qos);
      }

      RCLCPP_INFO(get_logger(), "[StaticTFRelay]: initialized");
    }

  private:
    std::map<std::string, geometry_msgs::msg::TransformStamped> outgoing_cache;
    std::map<std::string, geometry_msgs::msg::TransformStamped> incoming_cache;
    std::string tf_prefix_;

    rclcpp::Subscription<tf2_msgs::msg::TFMessage>::SharedPtr backend_tf_sub_;
    rclcpp::Subscription<tf2_msgs::msg::TFMessage>::SharedPtr frontend_tf_sub_;

    rclcpp::Publisher<tf2_msgs::msg::TFMessage>::SharedPtr backend_tf_pub_;
    rclcpp::Publisher<tf2_msgs::msg::TFMessage>::SharedPtr frontend_tf_pub_;

    void backend_tf_callback(const std::shared_ptr<tf2_msgs::msg::TFMessage> tf_msg) {
      int updates = 0;

      for (const geometry_msgs::msg::TransformStamped &tf : tf_msg->transforms) {
        if(tf_prefix_.length() > 1 && tf.child_frame_id.rfind(tf_prefix_, 0) == 0) continue; //Only allow TFs not about "us" to be relayed
        auto key = tf.header.frame_id + "/" + tf.child_frame_id;
        if(incoming_cache.count(key) && incoming_cache[key].header.stamp == tf.header.stamp) continue;
        incoming_cache[key] = std::move(tf);
        updates++;
      }

      if (updates > 0) {
        auto msg = std::make_unique<tf2_msgs::msg::TFMessage>();
        std::transform( 
            incoming_cache.begin(), 
            incoming_cache.end(),
            std::back_inserter(msg->transforms),
            [](auto &kv){ return kv.second;} 
        );
        frontend_tf_pub_->publish(std::move(msg));
      }
    };

    void frontend_tf_callback(std::unique_ptr<tf2_msgs::msg::TFMessage> tf_msg) {
      int updates = 0;

      for (geometry_msgs::msg::TransformStamped &tf : tf_msg->transforms) {
        if(tf.child_frame_id.rfind(tf_prefix_, 0) != 0 || tf.header.frame_id.rfind(tf_prefix_, 0) != 0) continue; //Only allow TFs about "us" to be pushed out
        auto key = tf.header.frame_id + "/" + tf.child_frame_id;
        if(outgoing_cache.count(key) && outgoing_cache[key].header.stamp == tf.header.stamp) continue;
        outgoing_cache[key] = std::move(tf);
        updates++;
      }

      if (updates > 0) {
        auto msg = std::make_unique<tf2_msgs::msg::TFMessage>();
        std::transform( 
            outgoing_cache.begin(), 
            outgoing_cache.end(),
            std::back_inserter(msg->transforms),
            [](auto &kv){ return kv.second;} 
        );
        backend_tf_pub_->publish(std::move(msg));
      }
    };
  };

}  // namespace MultirobotTFTools

#include <rclcpp_components/register_node_macro.hpp>
RCLCPP_COMPONENTS_REGISTER_NODE(MultirobotTFTools::StaticTFRelay)