import rclpy
from rclpy.node import Node
from tf2_msgs.msg import TFMessage
from rclpy.qos import QoSProfile, QoSReliabilityPolicy, QoSDurabilityPolicy
from geometry_msgs.msg import TransformStamped
from rclpy.callback_groups import ReentrantCallbackGroup


class TFRelay(Node):
    def __init__(self, **kwargs):
        super().__init__('tf_relay_node', start_parameter_services=False, **kwargs)
        namespace = self.get_namespace().strip("/")
        self.declare_parameter("robot_id", -1)
        self.declare_parameter("tf_prefix", f"{namespace}/")
        self.frame_prefix = self.get_parameter("tf_prefix").value
        self.get_logger().info(f"TF Prefix: {self.frame_prefix}")
        client_cb_group = ReentrantCallbackGroup()

        self.backendSub = self.create_subscription(
            msg_type=TFMessage,
            topic='/_tf',
            callback=self.backend_tf_callback,
            callback_group=client_cb_group,
            qos_profile=QoSProfile(
                reliability=QoSReliabilityPolicy.BEST_EFFORT, durability=QoSDurabilityPolicy.VOLATILE, depth=50)
        )
        self.frontendPub = self.create_publisher(
            msg_type=TFMessage,
            topic='/tf',
            callback_group=client_cb_group,
            qos_profile=QoSProfile(reliability=QoSReliabilityPolicy.RELIABLE, durability=QoSDurabilityPolicy.VOLATILE,depth=50))
        
        #Only republish tfs on the backend if we have a frame prefix
        if len(self.frame_prefix.strip("/")):
            self.frontendSub = self.create_subscription(
                msg_type=TFMessage,
                topic='/tf',
                callback=self.frontend_tf_callback,
                callback_group=client_cb_group,
                qos_profile=QoSProfile(
                    reliability=QoSReliabilityPolicy.BEST_EFFORT, durability=QoSDurabilityPolicy.VOLATILE, depth=50)
            )
            self.backendPub = self.create_publisher(
                msg_type=TFMessage,
                topic='/_tf',
                callback_group=client_cb_group,
                qos_profile=QoSProfile(reliability=QoSReliabilityPolicy.RELIABLE, durability=QoSDurabilityPolicy.VOLATILE,depth=50))

    def frontend_tf_callback(self,  msg: TFMessage):
        transforms: list[TransformStamped] = list(msg.transforms)
        # Only accept TFs that we have published on our namespace        
        if (not len(transforms) or 
                #not transforms[0].child_frame_id.startswith(self.frame_prefix) or
                not transforms[0].header.frame_id.startswith(self.frame_prefix)): return
        self.backendPub.publish(msg)
        
    def backend_tf_callback(self, msg: TFMessage):
        transforms: list[TransformStamped] = list(msg.transforms)
        #Ignore TFs we pushed out over the backend
        if (not len(transforms) or 
                transforms[0].child_frame_id.startswith(self.frame_prefix)): return
        self.frontendPub.publish(msg)