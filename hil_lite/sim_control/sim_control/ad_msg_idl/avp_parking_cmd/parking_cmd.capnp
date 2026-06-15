@0xbed807e473154309;

using Cxx = import "/capnp/c++.capnp";
$Cxx.namespace("senseAD::msg::avp_parking_cmd");

using StdMsgsHeader = import "/ad_msg_idl/std_msgs/header.capnp";

struct ParkingCMD {
  # Header include seq, timestamp(last node pub time), and frame_id(sensor model)
  header @0 :StdMsgsHeader.Header;

  # The time of cmd sent, in nano second.
  timestampNs @1 :UInt64;

  # parking slot target id, uint64(-1) is implied if target is invalid
  # type should same as senseauto-msgs/avp_smart_slam_msgs/msg/ParkingSlot.msg:id
  # do not forget to change type together
  id @2 :UInt64;
}
