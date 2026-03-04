import rclpy
from .tf_relay import TFRelay
from .static_tf_relay import TFStaticRelay
from .map_relay import MapTFRelay
from rclpy.executors import MultiThreadedExecutor
import sys

def main(argv=sys.argv[1:]):
    rclpy.init(args=sys.argv)
    executor = MultiThreadedExecutor()

    try:
        # tf_relay = TFRelay()
        tf_static_relay = TFStaticRelay()
        #executor.add_node(tf_relay)
        executor.add_node(tf_static_relay)

        # If we have a cslam namespace configuration, then use our map relay
        tf_static_relay.get_logger().info(f"Robot: {tf_static_relay.get_parameter('robot_id').value}")
        tf_static_relay.get_logger().info(f"TF Prefix: {tf_static_relay.get_parameter('tf_prefix').value}")
        if tf_static_relay.get_namespace().strip("/") == f"r{tf_static_relay.get_parameter('robot_id').value}":
            tf_static_relay.get_logger().info("Starting TF Map Relay")
            map_relay = MapTFRelay()
            executor.add_node(map_relay)

        try:
            executor.spin()
        finally:
            executor.shutdown()
            rclpy.try_shutdown()

    except KeyboardInterrupt:
        executor.shutdown()
        rclpy.try_shutdown()


if __name__ == '__main__':
    main()