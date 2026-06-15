@0x8b6b177e741b9c4d;

using Cxx = import "/capnp/c++.capnp";
$Cxx.namespace("chery::rscl::cam_can_input");

using FrameType=import "/ad_msg_idl/perception/perception.capnp";
struct CheryCamCanInput {
    roadgeometryframe @0 :FrameType.RoadGeometryFrame;
    roadsemanticframe @1 :FrameType.RoadSemanticsFrame;
    trafficlightsign3dframe @2 :FrameType.TrafficLightSign3dFrame;
    gopframe @3 :FrameType.ObjectFrame; 
    
}