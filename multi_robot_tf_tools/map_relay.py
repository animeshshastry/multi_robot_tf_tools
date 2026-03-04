import rclpy
from rclpy.node import Node
from tf2_msgs.msg import TFMessage
from rclpy.qos import QoSProfile, QoSReliabilityPolicy, QoSDurabilityPolicy
from geometry_msgs.msg import TransformStamped
import tf_transformations as tf_t
import re

FRAME_REGEX='robot([\d]+)_map'

class MapTFRelay(Node):

    def __init__(self, **kwargs):
        super().__init__('map_tf_relay', start_parameter_services=False, **kwargs)
        namespace = self.get_namespace()
        self.declare_parameter("robot_id", -1)
        self.declare_parameter("tf_prefix", str(namespace) + '/')
        self.frame_prefix = self.get_parameter("tf_prefix").value

        self.map_subs = self.create_subscription(
            msg_type=TransformStamped,
            topic="cslam/reference_frames",
            callback=self.map_callback,
            qos_profile=QoSProfile(
                reliability=QoSReliabilityPolicy.RELIABLE, durability=QoSDurabilityPolicy.TRANSIENT_LOCAL, depth=1)
        )

        self.backendPub = self.create_publisher(
            msg_type=TFMessage,
            topic='/_tf',
            qos_profile=QoSProfile(reliability=QoSReliabilityPolicy.RELIABLE, durability=QoSDurabilityPolicy.VOLATILE,depth=10))
        
        self.pub = self.create_publisher(
            msg_type=TFMessage,
            topic='/tf',
            qos_profile=QoSProfile(reliability=QoSReliabilityPolicy.RELIABLE, durability=QoSDurabilityPolicy.VOLATILE,depth=10))
        self.outgoing_tf = None
        self.internal_tf = None
        self.pub_timer = self.create_timer(0.5, self.publish_tfs)

    def map_callback(self, msg: TransformStamped):
        if msg.child_frame_id == msg.header.frame_id: return

        # pattern = 
        # text = '<title>hello</title>'
        if match := re.search(FRAME_REGEX, msg.header.frame_id, re.IGNORECASE):
            orgin_robot = match.group(1)
            msg.header.frame_id = f"r{orgin_robot}/map"
            msg.child_frame_id = self.frame_prefix + "map"
            self.outgoing_tf = msg

            self.internal_tf = TransformStamped()
            #For us -- we want our map frame to be the reference frame, so we reverse the transform
            self.internal_tf.header.frame_id = self.frame_prefix + "map"
            self.internal_tf.child_frame_id = f"r{orgin_robot}/map"
            matrix = tf_t.concatenate_matrices(tf_t.translation_matrix(msg.transform.translation), 
                                                  tf_t.quaternion_matrix(msg.transform.rotation))
            inverse = tf_t.inverse_matrix(matrix)
            self.internal_tf.transform.translation = tf_t.translation_from_matrix(inverse)
            self.internal_tf.transform.rotation = tf_t.quaternion_from_matrix(matrix)

    def publish_tfs(self):
        if not self.outgoing_tf or not self.internal_tf: return
        
        self.outgoing_tf.header.stamp = self.get_clock().now()
        self.internal_tf.header.stamp = self.get_clock().now()
        self.backendPub.publish(self.outgoing_tf)
        self.pub.publish(self.internal_tf)
