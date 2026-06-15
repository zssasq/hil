@0xa8116edd15154b7e;

using Cxx = import "/capnp/c++.capnp";
$Cxx.namespace("chery::rscl::active_safety");

using StdHeader = import "/ad_msg_idl/std_msgs/header.capnp";

struct ActiveSafetySetting {
  header @0 : StdHeader.Header;
  fcwWarnDistance @1 : Int32;
  fcwSettingSt @2 : Int32;
  aebSettingSt @3 : Int32;
}
