
#include "common/camera_encode.h"

#include <cstring>
#include <memory>
#include <functional>

#include "common/logging.h"

namespace hil {
namespace common {

ImagePipeline::ImagePipeline(int src_w,
    int                          src_h,
    AVPixelFormat                src_fmt,
    int                          dst_w,
    int                          dst_h,
    AVPixelFormat                dst_fmt)
    : src_w_(src_w),
      src_h_(src_h),
      src_fmt_(src_fmt),
      dst_w_(dst_w),
      dst_h_(dst_h),
      dst_fmt_(dst_fmt) {
    sws_ctx_ = sws_getContext(src_w_, src_h_, src_fmt, dst_w, dst_h, dst_fmt,
        SWS_FAST_BILINEAR, NULL, NULL, NULL);
    if (!sws_ctx_) {
        LOG(ERROR) << "Dont init SWSContext!";
        valid_ = false;
    } else {
        out_frame_         = av_frame_alloc();
        out_frame_->format = dst_fmt;
        out_frame_->width  = dst_w;
        out_frame_->height = dst_h_;
        int ret            = av_image_alloc(
            out_frame_->data, out_frame_->linesize, dst_w, dst_h_, dst_fmt, 32);
        if (ret < 0) {
            LOG(ERROR) << "Alloc frame failed";
            valid_ = false;
        }
    }
}

ImagePipeline::ImagePipeline(
    int w, int h, AVPixelFormat src_fmt, AVPixelFormat dst_fmt)
    : ImagePipeline(w, h, src_fmt, w, h, dst_fmt) {}

ImagePipeline::ImagePipeline(
    int src_w, int src_h, int dst_w, int dst_h, AVPixelFormat pix_fmt)
    : ImagePipeline(src_w, src_h, pix_fmt, dst_w, dst_h, pix_fmt) {}

ImagePipeline::~ImagePipeline() {
    if (sws_ctx_ != nullptr) {
        sws_freeContext(sws_ctx_);
    }
    if (out_frame_) {
        av_freep(&out_frame_->data[0]);
        av_frame_free(&out_frame_);
    }
}
bool ImagePipeline::Process(AVFrame* src_frame, AVFrame** dst_frame) {
    if (!valid_) return false;
    auto h = sws_scale(sws_ctx_, src_frame->data, src_frame->linesize, 0,
        src_frame->height, out_frame_->data, out_frame_->linesize);

    *dst_frame = out_frame_;
    return true;
}

CameraEncoder::CameraEncoder(
    int src_w, int src_h, int dst_w, int dst_h, int fps)
    : in_w_(src_w),
      in_h_(src_h),
      out_w_(dst_w),
      out_h_(dst_h),
      fps_(fps),
      data_buffer_(dst_w * dst_h * 3 / 2) {
    Init();
}

CameraEncoder::CameraEncoder(int width, int height, int fps)
    : CameraEncoder(width, height, width, height, fps) {}

CameraEncoder::~CameraEncoder() { Destory(); }

bool CameraEncoder::Init() {
    codec_ = avcodec_find_encoder(AV_CODEC_ID_HEVC);

    if (!codec_) {
        LOG(ERROR) << "Codec not found!";
        return false;
    }

    codec_context_ = avcodec_alloc_context3(codec_);
    if (!codec_context_) {
        LOG(ERROR) << "Could not allocate codec context!";
        return false;
    }

    codec_context_->bit_rate     = 2000000;        // 设置比特率为 2Mbps
    codec_context_->width        = out_w_;         // 图像宽度
    codec_context_->height       = out_h_;         // 图像高度
    codec_context_->time_base    = {1, fps_};      // 设置帧率为 30 fps
    codec_context_->gop_size     = 12;             // 设置为全 I 帧
    codec_context_->max_b_frames = 0;              // 禁用 B 帧
    codec_context_->pix_fmt = AV_PIX_FMT_YUV420P;  // 输出格式为 YUV 4:2:0
    codec_context_->delay   = 0;
    codec_context_->profile = FF_PROFILE_HEVC_MAIN;  // 设置为 H.265 主配置文件

    int ret = 0;

#if defined(FF_API_NVENC_OLD_NAME)
    if ((ret = av_dict_set(&codec_param_, "preset", "fast", 0)) < 0) {
        av_strerror(ret, errbuf_, sizeof(errbuf_));
        LOG(ERROR) << "preset set failed: " << errbuf_;
        return false;
    }
    if ((ret = av_dict_set(&codec_param_, "tune", "zerolatency", 0)) < 0) {
        av_strerror(ret, errbuf_, sizeof(errbuf_));
        LOG(ERROR) << "tune set failed: " << errbuf_;
        return false;
    }
    if ((ret = av_dict_set(&codec_param_, "delay", "0", 0)) < 0) {
        av_strerror(ret, errbuf_, sizeof(errbuf_));
        LOG(ERROR) << "delay set failed: " << errbuf_;
        return false;
    }
#else
    codec_context_->flags |= AV_CODEC_FLAG_GLOBAL_HEADER;  // 全局头部
    if ((ret = av_opt_set(
             codec_context_->priv_data, "preset", "ultrafast", 0)) < 0) {
        av_strerror(ret, errbuf_, sizeof(errbuf_));
        LOG(ERROR) << "preset set failed: " << errbuf_;
        return false;
    }
    if ((ret = av_opt_set(
             codec_context_->priv_data, "tune", "zerolatency", 0)) < 0) {
        av_strerror(ret, errbuf_, sizeof(errbuf_));
        LOG(ERROR) << "tune set failed: " << errbuf_;
        return false;
    }
    // ffmpeg < 4.3: https://trac.ffmpeg.org/wiki/Encode/H.265
    if ((ret = av_dict_set(&codec_param_, "x265-params", "keyint=1", 0)) < 0) {
        av_strerror(ret, errbuf_, sizeof(errbuf_));
        LOG(ERROR) << "x265-params set failed: " << errbuf_;
        return false;
    }
#endif

    if (avcodec_open2(codec_context_, codec_, &codec_param_) < 0) {
        LOG(ERROR) << "Could not open codec!";
        return false;
    }

    av_frame_         = av_frame_alloc();
    av_frame_->format = AV_PIX_FMT_YUV420P;
    av_frame_->width  = in_w_;
    av_frame_->height = in_h_;
    ret = av_image_alloc(av_frame_->data, av_frame_->linesize, in_w_, in_h_,
        AV_PIX_FMT_YUV420P, 32);
    if (ret < 0) {
        av_strerror(ret, errbuf_, sizeof(errbuf_));
        LOG(ERROR) << "Alloc frame failed: " << errbuf_;
        return false;
    }

    // init packet
    av_init_packet(&av_packet_);

    if (in_w_ != out_w_ || in_h_ != out_h_) {
        // only for resize
        pipeline_ = std::make_shared<ImagePipeline>(
            in_w_, in_h_, out_w_, out_h_, AV_PIX_FMT_YUV420P);
    } else {
        pipeline_ = nullptr;
    }

    return true;
}

bool CameraEncoder::Destory() {
    if (codec_param_) {
        av_dict_free(&codec_param_);
    }
    if (av_frame_) {
        av_freep(&av_frame_->data[0]);
        av_frame_free(&av_frame_);
    }

    if (codec_context_) {
        avcodec_free_context(&codec_context_);
    }
    avcodec_close(codec_context_);
    return true;
}

size_t CameraEncoder::Encode(
    const uint8_t* src, const size_t size, uint8_t** dst, bool* is_i_frame) {
    // 如果是 rgba，需要见转到 yuv420p

    // av_frame 中有数据对齐，逐行复制
    // yuv420p: 3个数据平面
    //  0: w * h
    //  1: w/2 * h/2
    //  2: w/2 * h/2
    std::lock_guard<std::mutex> lock(mutex_);
    int                         w = in_w_, h = in_h_;
    for (int i = 0; i < h; ++i) {
        std::memcpy(
            av_frame_->data[0] + av_frame_->linesize[0] * i, src + i * w, w);
    }
    for (int i = 0; i < h / 2; ++i) {
        std::memcpy(av_frame_->data[1] + av_frame_->linesize[1] * i,
            src + w * h + i * w / 2, w / 2);
    }
    for (int i = 0; i < h / 2; ++i) {
        std::memcpy(av_frame_->data[2] + av_frame_->linesize[2] * i,
            src + w * h + w * h / 4 + i * w / 2, w / 2);
    }

    AVFrame* scaled_frame = nullptr;
    if (pipeline_) {
        pipeline_->Process(av_frame_, &scaled_frame);
    } else {
        scaled_frame = av_frame_;
    }

    av_packet_.data = nullptr;
    av_packet_.size = 0;

    // 发送帧到编码器
    int ret;
    if ((ret = avcodec_send_frame(codec_context_, scaled_frame)) < 0) {
        av_strerror(ret, errbuf_, sizeof(errbuf_));
        LOG(ERROR) << "Error sending frame for encoding: " << errbuf_;
        return 0;
    }

    // 获取编码后的包
    if ((ret = avcodec_receive_packet(codec_context_, &av_packet_)) < 0) {
        av_strerror(ret, errbuf_, sizeof(errbuf_));
        LOG(ERROR) << "Error receiving packet after encoding:" << errbuf_;
        return 0;
    }

    size_t encoded_size = av_packet_.size;
    std::memcpy(data_buffer_.data(), av_packet_.data, av_packet_.size);

    if (is_i_frame) {
        *is_i_frame = av_packet_.flags & AV_PKT_FLAG_KEY;
    }

    av_packet_unref(&av_packet_);
    *dst = data_buffer_.data();

    return encoded_size;
}

}  // namespace common
}  // namespace hil