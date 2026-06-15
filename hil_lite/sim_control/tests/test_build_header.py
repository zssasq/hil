import capnp
from sim_control.ad_msg_idl.std_msgs import header_capnp


def test_header():
    header = header_capnp.Header.new_message()
    header.seq = 0x12
    header.frameId = "frame_1"
    header.time.nanoSec = 6789

    h_dict = header.to_dict()

    assert header.seq == 18
    assert len(h_dict) == 3
    assert h_dict["frameId"] == "frame_1"
