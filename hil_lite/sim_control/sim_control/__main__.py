import capnp
from ad_msg_idl.std_msgs import header_capnp

header = header_capnp.Header.new_message()


header.seq = 0x12
header.frameId = "frame_1"
header.time.nanoSec = 6789

h_dict = header.to_dict()

print(h_dict)
