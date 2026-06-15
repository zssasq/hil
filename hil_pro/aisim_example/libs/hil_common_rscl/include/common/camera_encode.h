#pragma once

#include <memory>
#include <vector>
#include <mutex>

extern "C" {
#include <libavcodec/avcodec.h>
#include <libavformat/avformat.h>
#include <libavutil/avutil.h>
#include <libavutil/imgutils.h>
#include <libswscale/swscale.h>
#include <libavutil/opt.h>
}

namespace hil {
namespace common {

class ImagePipeline {
 public:
    ImagePipeline(int src_w,
        int           src_h,
        AVPixelFormat src_fmt,
        int           dst_w,
        int           dst_h,
        AVPixelFormat dst_fmt);

    ImagePipeline(int w, int h, AVPixelFormat src_fmt, AVPixelFormat dst_fmt);

    ImagePipeline(int src_w,
        int           src_h,
        int           dst_w,
        int           dst_h,
        AVPixelFormat pix_fmt = AV_PIX_FMT_YUV420P);

    ~ImagePipeline();

    bool Process(AVFrame* src_frame, AVFrame** dst_frame);

 private:
    int           src_w_, src_h_;
    int           dst_w_, dst_h_;
    AVPixelFormat src_fmt_, dst_fmt_;
    SwsContext*   sws_ctx_;
    AVFrame*      out_frame_;
    bool          valid_{true};
};

class CameraEncoder {
 public:
    CameraEncoder(
        int src_w, int src_h, int dst_w, int dst_h, int fps = 10, int gpu_id = 0);
    CameraEncoder(int width, int height, int fps = 10, int gpu_id = 0);

    ~CameraEncoder();

    bool Init();
    bool Destory();

    size_t Encode(const uint8_t* src,
        const size_t             size,
        uint8_t**                dst,
        bool*                    is_i_frame = nullptr);

    inline int GetWidth() const { return out_w_; }
    inline int GetHeight() const { return out_h_; }

 private:
    AVCodec*        codec_{nullptr};
    AVCodecContext* codec_context_{nullptr};
    AVDictionary*   codec_param_{nullptr};

    AVFrame* av_frame_;
    AVPacket av_packet_;

    std::mutex mutex_;

    std::shared_ptr<ImagePipeline> pipeline_;

    char                 errbuf_[AV_ERROR_MAX_STRING_SIZE];
    std::vector<uint8_t> data_buffer_;

    int in_w_, in_h_;
    int out_w_, out_h_, fps_;
    int gpu_id_;
};

}  // namespace common
}  // namespace hil
