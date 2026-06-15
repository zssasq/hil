@0x8409787de79e38dc;

using Cxx = import "/capnp/c++.capnp";
$Cxx.namespace("senseAD::msg::pap_switch");

struct PAPSwitchReq {
  toParkingMode @0 :Bool;
}

struct PAPSwitchResp {
  inParking @0 :Bool;
}