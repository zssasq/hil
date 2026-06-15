import time
from typing import Sequence
import capnp
from sim_control.ad_msg_idl.perception.perception_capnp import ObjectFrame, Object


def test_build_object_frame():
    object_frame = ObjectFrame.new_message()

    object_frame.header.seq = 0x12
    object_frame.header.frameId = "frame_1"
    object_frame.header.time.nanoSec = 6789

    object_frame.frameTimestampNs = time.time_ns()
    object_frame.sensorId = 39

    object_items: Sequence[Object] = object_frame.init("perceptionObjectList", 2)

    object_item = object_items[0]
    object_item.sensorId = 0x08

    object_item.label = 2

    assert len(object_frame.perceptionObjectList) == 2
    assert object_frame.sensorId == 39
