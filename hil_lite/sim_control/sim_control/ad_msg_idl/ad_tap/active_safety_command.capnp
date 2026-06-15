@0xd0c144a7696152f7;

using Cxx = import "/capnp/c++.capnp";
$Cxx.namespace("chery::rscl::active_safety");

using StdHeader = import "/ad_msg_idl/std_msgs/header.capnp";

struct ActiveSafetyTarget {
  # 商汤提供计算减速度所需的信号
  id @0 : UInt32;
}

struct ActiveSafetyCommand {
  header @0 : StdHeader.Header;
  fcm2AebReqTyp @1 : Bool;
  fcm2AebTarDec @2 : Float32;
  fcm2AebTarDecVld @3 : Bool;
  fcm2AwbReq @4 : Bool;
  fcm2AwbLvl @5 : Int32;
  fcm2BrkPreFillReq @6 : Bool;
  fcm2AbaReq @7 : Bool;
  fcm2AbaLvl @8 : Int32;
  fcm2Avl @9 : Bool;
  adccHWRequest @10 : Bool;
  adccPPMRequest @11 : Bool;
  ads2AEBStatus @12 : Int32;
  ads2FCWStatus @13 : Int32;
  activeSafetyTarget @14 : ActiveSafetyTarget;
}
