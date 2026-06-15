#ifndef SRC_COMMON_CAMERA_DECODE_H_
#define SRC_COMMON_FFMPEG_DECODE_H_

#include <opencv2/opencv.hpp>
extern "C" {
#include <libavcodec/avcodec.h>
#include <libavformat/avformat.h>
#include <libswscale/swscale.h>
}

namespace hil {
namespace common {

class CameraDecode {
 public:
    CameraDecode();
    ~CameraDecode();
    bool    Init();
    bool    Destroy();
    cv::Mat Decode(uint8_t *data, uint32_t data_size);
    bool    Decode(uint8_t *data, uint32_t data_size, cv::Mat &dst);

 private:
    const AVCodec * codec;
    AVCodecContext *codec_context;
    AVFrame *       avframe_yuv;
};

}  // namespace common
}  // namespace hil

#endif  // SRC_COMMON_FFMPEG_DECODE_H_
