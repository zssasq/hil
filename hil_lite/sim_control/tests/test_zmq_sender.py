import time
from typing import Sequence
import capnp
from sim_control.senders import sender_factory as sf
from sim_control.ad_msg_idl.perception.perception_capnp import ObjectFrame, Object


def test_zmq_sender_create():
    config = {"type": "zmq", "port": 48190, "x": 10}
    sender = sf.SenderFactory.create_sender(config)
    assert sender is not None

    state = sender.send(b"test data")
    assert state == False

    sender.open()
    state = sender.send(b"test data")
    assert state

    sender.close()


def build_object_frame():
    object_frame = ObjectFrame.new_message()

    object_frame.header.seq = 0
    object_frame.header.frameId = ""
    object_frame.header.time.nanoSec = time.time_ns()

    object_frame.frameTimestampNs = time.time_ns()
    object_frame.sensorId = 42

    object_items: Sequence[Object] = object_frame.init("perceptionObjectList", 2)

    object_item = object_items[0]
    object_item.sensorId = 42
    object_item.label = 2

    return object_frame


def zmq_sender_send():
    config = {"type": "zmq", "port": 48190}
    sender = sf.SenderFactory.create_sender(config)
    assert sender is not None

    object_frame = build_object_frame()
    frame_seq = 0

    sender.open()
    time.sleep(1)
    # sender.send(data)
    # time.sleep(1)
    while True:
        frame_seq += 1
        object_frame.frameTimestampNs = time.time_ns()
        object_frame.header.seq = frame_seq
        data = object_frame.to_bytes()
        res = sender.send(data)
        print(f"send msg state: {res}")
        time.sleep(0.1)
    sender.close()


if __name__ == "__main__":
    zmq_sender_send()
