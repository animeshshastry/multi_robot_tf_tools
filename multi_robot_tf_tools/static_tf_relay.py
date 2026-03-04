import rclpy
from rclpy.node import Node
from tf2_msgs.msg import TFMessage
from rclpy.qos import DurabilityPolicy
from rclpy.qos import HistoryPolicy
from rclpy.qos import QoSProfile
from geometry_msgs.msg import TransformStamped
from rclpy.callback_groups import ReentrantCallbackGroup

class TFStaticRelay(Node):

    def __init__(self, **kwargs):
        super().__init__('tf_static_relay_node', **kwargs)
        namespace = self.get_namespace().strip("/")
        self.declare_parameter("robot_id", -1)
        self.declare_parameter("tf_prefix", f"{namespace}/")
        self.frame_prefix = self.get_parameter("tf_prefix").value
        self.get_logger().info(f"TF Prefix: {self.frame_prefix}")
        client_cb_group = ReentrantCallbackGroup()

        self.outgoing_cache: dict[str, TransformStamped] = dict()
        self.incoming_cache: dict[str, TransformStamped] = dict()

        self.backend_static_subscription = self.create_subscription(
            msg_type=TFMessage,
            topic='/_tf_static',
            callback=self.backend_tf_callback,
            callback_group=client_cb_group,
            qos_profile=QoSProfile(
                depth=10,
                durability=DurabilityPolicy.TRANSIENT_LOCAL,
                history=HistoryPolicy.KEEP_LAST)
        )

        self.frontend_static_publisher = self.create_publisher(
            msg_type=TFMessage,
            topic='/tf_static',
            callback_group=client_cb_group,
            qos_profile=QoSProfile(                
                depth=1,
                durability=DurabilityPolicy.TRANSIENT_LOCAL,
                history=HistoryPolicy.KEEP_LAST))

        if len(self.frame_prefix.strip("/")):
            self.frontend_static_subscription = self.create_subscription(
                msg_type=TFMessage,
                topic='/tf_static',
                callback=self.frontend_tf_callback,
                callback_group = client_cb_group,
                qos_profile=QoSProfile(
                    depth=10,
                    durability=DurabilityPolicy.TRANSIENT_LOCAL,
                    history=HistoryPolicy.KEEP_LAST)
            )

            self.backend_static_publisher = self.create_publisher(
                msg_type=TFMessage,
                topic='/_tf_static',
                callback_group=client_cb_group,
                qos_profile=QoSProfile(                
                        depth=1,
                        durability=DurabilityPolicy.TRANSIENT_LOCAL,
                        history=HistoryPolicy.KEEP_LAST))


    def frontend_tf_callback(self,  msg: TFMessage):
        transforms: list[TransformStamped] = list(msg.transforms)
        updates = 0
        # Only accept TFs that we have published on our namespace        
        for transform in transforms:
            if not transform.child_frame_id.startswith(self.frame_prefix): continue
            key = f"{transform.header.frame_id}/{transform.child_frame_id}"
            if key in self.outgoing_cache and self.outgoing_cache[key].header.stamp == transform.header.stamp: continue
            self.outgoing_cache[key] = transform
            updates += 1
            
        if updates > 0:
            self.get_logger().info(f"Pushing out front-end updates")
            self.backend_static_publisher.publish(TFMessage(transforms=list(self.outgoing_cache.values())))
        
    def backend_tf_callback(self, msg: TFMessage):
        transforms: list[TransformStamped] = list(msg.transforms)
        updates = 0
        #Ignore TFs we pushed out over the backend        
        for transform in transforms:
            if transform.child_frame_id.startswith(self.frame_prefix): continue
            key = f"{transform.header.frame_id}/{transform.child_frame_id}"
            if key in self.incoming_cache and self.incoming_cache[key].header.stamp == transform.header.stamp: continue
            self.incoming_cache[key] = transform
            updates += 1
            
        if updates > 0:
            self.get_logger().info(f"Pushing out back-end updates")
            self.frontend_static_publisher.publish(TFMessage(transforms=list(self.incoming_cache.values())))

