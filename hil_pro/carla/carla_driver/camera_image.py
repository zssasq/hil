import cstruct


class SyncBytes(cstruct.MemCStruct):
    __def__ = """
        struct SyncBytes {
            uint8_t sync0;
            uint8_t sync1;
        };
"""


SYNCBYTES = SyncBytes(bytes([0xAA, 0xBB]))


class ImageFormat(cstruct.CEnum):
    __size__ = 1
    __def__ = """
        enum ImageFormat {
            YUV422 = 1,
            YUV420,
            RGB8,
            BGR8,

            H264 = 5,
            HEVC
        };
"""


class FrameType(cstruct.CEnum):
    __size__ = 1
    __def__ = """
        enum FrameType { PB = 1, I = 2 };
"""


class CameraHeader(cstruct.MemCStruct):
    __byte_order__ = cstruct.LITTLE_ENDIAN
    __def__ = """
        struct CameraHeader {
            struct SyncBytes sync;
            uint64_t idx;
            uint64_t send_time_ns;
            uint64_t exposure_time_ns;

            enum ImageFormat image_format;
            enum FrameType frame_type;

            uint16_t width;
            uint16_t height;
            uint64_t data_len;
            uint32_t crc32;
        };
        
"""


class RawData:
    def __init__(self) -> None:
        self.data: bytes = None
        self.cap_len: int = 0
        self.time_ns: int = 0
        self.request_ns: int = 0


class TopicRawData:
    def __init__(self, topic_name: str, data: RawData) -> None:
        self.topic_name: str = topic_name
        self.data: RawData = data
