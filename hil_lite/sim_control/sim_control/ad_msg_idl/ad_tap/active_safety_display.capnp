@0xd751255db996b917;

using Cxx = import "/capnp/c++.capnp";
$Cxx.namespace("chery::rscl::active_safety");

using StdHeader = import "/ad_msg_idl/std_msgs/header.capnp";

struct ActiveSafetyDisplay {
  header @0 : StdHeader.Header;
  targetObjID @1 : UInt32;
  targetObjColor @2 : Int32;
  targetObjType @3 : Int32;
  targetObjPosX @4 : Float32;
  targetObjPosY @5 : Float32;
  targetObjSpdX @6 : Float32;
  fcwSts @7 : Int32;
  aebSts @8 : Int32;
  fcwWarnDist @9 : Int32;
  fcwActiveSt @10 : Int32;
  aebActiveSt @11 : Int32;
}
