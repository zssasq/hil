@0x8b6b177e741b9c4d;

using Cxx = import "/capnp/c++.capnp";
$Cxx.namespace("chery::rscl::obstacle");

using FrameType=import "/ad_msg_idl/perception/perception.capnp";
struct CheryObstacleInput {
    nvPvbFrame @0 :FrameType.ObjectFrame;
    nvGopFrame @1 :FrameType.ObjectFrame;
    
}