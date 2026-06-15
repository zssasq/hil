#pragma once

#include <string>
#include <vector>
#include <unordered_map>
#include <ostream>

namespace hil {
namespace common {

const uint64_t DEFAULT_IMAGE_SIZE = 1000 * 1024 * 10;  // 10M

struct SyncBytes {
    uint8_t sync0;
    uint8_t sync1;
};
static_assert(sizeof(SyncBytes) == 2, "Incorrect size of SyncBytes");

const SyncBytes SYNCBYTES = {0xAA, 0xBB};
enum ImageFormat : uint8_t {
    YUV422 = 1,
    YUV420,
    RGB8,
    BGR8,

    H264 = 5,
    HEVC
};

enum FrameType : uint8_t { PB = 1, I = 2 };

static std::unordered_map<std::string, ImageFormat> kStringToImageFormat{
    {"yuv422", YUV422}, {"yuv420", YUV420}, {"rgb8", RGB8}, {"bgr8", BGR8},
    {"h264", H264}, {"hevc", HEVC}};
#pragma pack(push, 1)
struct CameraHeader {
    SyncBytes sync;
    uint64_t  idx;
    uint64_t  send_time_ns;
    uint64_t  exposure_time_ns;

    ImageFormat image_format;
    FrameType   frame_type;

    uint16_t             width;
    uint16_t             height;
    uint64_t             data_len;
    uint32_t             crc32;
    friend std::ostream& operator<<(std::ostream& out,  // NOLINT
        const CameraHeader&                       header) {
        out << "idx : " << header.idx << " width : " << header.width
            << " height : " << header.height
            << " data_len : " << header.data_len << " crc32 : " << header.crc32
            << " image_format : " << static_cast<int>(header.image_format)
            << " frame_type : " << static_cast<int>(header.frame_type)
            << " send_time_ns : " << header.send_time_ns
            << " exposure_time_ns : " << header.exposure_time_ns
            << " exposure_time_ns : " << header.exposure_time_ns;

        return out;
    }
};
#pragma pack(pop)
static_assert(sizeof(CameraHeader) == 44, "Incorrect size of CameraHeader");
struct CameraImage {
    CameraHeader header;
    std::string  data_buffer;
};
struct CameraImageArray {
    std::vector<CameraImage> camera_images;
};

}  // namespace common
}  // namespace hil
