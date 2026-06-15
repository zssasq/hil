@0xf01770bbbaff6c07;

using Cxx = import "/capnp/c++.capnp";
$Cxx.namespace("senseAD::msg::mcu");

using StdHeader = import "/ad_msg_idl/std_msgs/header.capnp";

struct PAPStatusOut{
    header @0 :StdHeader.Header;
    
    papStatus @1 : UInt8;
    papChangestate @2 :UInt8;
    papStatusWarning @3:UInt8;
}

struct PAPParkingReq{
     header @0 :StdHeader.Header;
     parkingReq @1:UInt8;
     parkingStatus @2 :UInt8;

}

struct EMstate{
    header @0 :StdHeader.Header;
    emSwcState @1: UInt8;
}

struct UdpRaw {
  header @0 :StdHeader.Header;
  dataSize @1: UInt32;
  udpData @2: Data;
}
