
#include "common/camera_encode.h"

#include <cstring>
#include <memory>
#include <functional>

#include "common/logging.h"
#include <iostream>
#include <algorithm>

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
      dst_fmt_(dst_fmt),
      sws_ctx_(nullptr),
      out_frame_(nullptr),
      valid_(true) {
    sws_ctx_ = sws_getContext(src_w_, src_h_, src_fmt, dst_w_, dst_h_, dst_fmt_,
        SWS_FAST_BILINEAR, NULL, NULL, NULL);
    if (!sws_ctx_) {
        LOG(ERROR) << "Dont init SWSContext!";
        valid_ = false;
        return;
    }
    out_frame_ = av_frame_alloc();
    if (!out_frame_) {
        LOG(ERROR) << "Alloc out_frame_ failed";
        valid_ = false;
        sws_freeContext(sws_ctx_);
        sws_ctx_ = nullptr;
        return;
    }
    out_frame_->format = dst_fmt_;
    out_frame_->width  = dst_w_;
    out_frame_->height = dst_h_;
    int ret            = av_image_alloc(
        out_frame_->data, out_frame_->linesize, dst_w_, dst_h_, dst_fmt_, 32);
    if (ret < 0) {
        LOG(ERROR) << "Alloc frame failed";
        valid_ = false;
        av_frame_free(&out_frame_);
        out_frame_ = nullptr;
        sws_freeContext(sws_ctx_);
        sws_ctx_ = nullptr;
    }
}

ImagePipeline::ImagePipeline(
    int w, int h, AVPixelFormat src_fmt, AVPixelFormat dst_fmt)
    : ImagePipeline(w, h, src_fmt, w, h, dst_fmt) {}

ImagePipeline::ImagePipeline(
    int src_w, int src_h, int dst_w, int dst_h, AVPixelFormat pix_fmt)
    : ImagePipeline(src_w, src_h, pix_fmt, dst_w, dst_h, pix_fmt) {}

ImagePipeline::~ImagePipeline() {
    if (out_frame_) {
        av_freep(&out_frame_->data[0]);
        av_frame_free(&out_frame_);
        out_frame_ = nullptr;
    }
    if (sws_ctx_ != nullptr) {
        sws_freeContext(sws_ctx_);
        sws_ctx_ = nullptr;
    }
}

bool ImagePipeline::Process(AVFrame* src_frame, AVFrame** dst_frame) {
    if (!valid_ || !src_frame || !out_frame_ || !sws_ctx_) return false;
    sws_scale(sws_ctx_, src_frame->data, src_frame->linesize, 0,
        src_frame->height, out_frame_->data, out_frame_->linesize);

    *dst_frame = out_frame_;
    return true;
}

CameraEncoder::CameraEncoder(
    int src_w, int src_h, int dst_w, int dst_h, int fps, int gpu_id)
    : in_w_(src_w),
      in_h_(src_h),
      out_w_(dst_w),
      out_h_(dst_h),
      fps_(fps),
      gpu_id_(gpu_id),
      data_buffer_(dst_w * dst_h * 3 / 2),
      pipeline_(nullptr),
      codec_(nullptr),
      codec_context_(nullptr),
      av_frame_(nullptr) {
    if (!Init()) {
        throw std::runtime_error("Init camera encoder failed");
    }
    av_log(NULL, AV_LOG_INFO, "Codec init successful\n");
}

CameraEncoder::CameraEncoder(int width, int height, int fps, int gpu_id)
    : CameraEncoder(width, height, width, height, fps, gpu_id) {}

CameraEncoder::~CameraEncoder() { Destory(); }

bool CameraEncoder::Init() {
    av_log_set_level(AV_LOG_DEBUG);

    codec_ = avcodec_find_encoder_by_name("hevc_nvenc");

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
    codec_context_->gop_size     = 30;             //
    codec_context_->max_b_frames = 0;              // 禁用 B 帧
    codec_context_->pix_fmt = AV_PIX_FMT_NV12;  // 输出格式为 YUV 4:2:0
    codec_context_->delay   = 0;
    codec_context_->profile = FF_PROFILE_HEVC_MAIN;  // 设置为 H.265 主配置文件
    codec_context_->thread_count = 1;

    int ret = 0;
    std::string gpu_option = std::to_string(gpu_id_);


#if defined(FF_API_NVENC_OLD_NAME)
    const char* preset      = "fast";
    const char* tune        = "ll";
    const char* zerolatency = "1";
    // Rate Control：constqp：每帧固定 QP，画质最稳定 → 用 CQ=18 ~ 23, 越小越好
    if ((ret = av_dict_set(&codec_param_, "preset", preset, 0)) < 0 ||
        (ret = av_dict_set(&codec_param_, "tune", tune, 0)) < 0 ||
        (ret = av_dict_set(&codec_param_, "zerolatency", zerolatency, 0)) < 0 ||
        (ret = av_dict_set(&codec_param_, "rc", "constqp", 0)) < 0 ||
        (ret = av_dict_set(&codec_param_, "qp", "20", 0)) < 0 ||
        (ret = av_dict_set(&codec_param_, "delay", "0", 0)) < 0 ||
        (ret = av_dict_set(&codec_param_, "gpu", gpu_option.c_str(), 0)) < 0) {
        av_strerror(ret, errbuf_, sizeof(errbuf_));
        LOG(ERROR) << "Failed to set codec parameters: " << errbuf_;
        return false;
    }
#else
    // ffmpeg < 4.3: https://trac.ffmpeg.org/wiki/Encode/H.265， keyint=1
    // 表示每帧都是 I 帧
    codec_context_->flags |= AV_CODEC_FLAG_GLOBAL_HEADER;
    if ((ret = av_opt_set(
             codec_context_->priv_data, "preset", "ultrafast", 0)) < 0 ||
        (ret = av_opt_set(
             codec_context_->priv_data, "tune", "zerolatency", 0)) < 0 ||
        (ret = av_dict_set(&codec_param_, "x265-params", "keyint=1", 0)) < 0 ||
        (ret = av_dict_set(&codec_param_, "gpu", gpu_option.c_str(), 0)) < 0) {
        av_strerror(ret, errbuf_, sizeof(errbuf_));
        LOG(ERROR) << "Failed to set encoding options: " << errbuf_;
        return false;
    }
#endif
    
    ret = av_opt_set(codec_context_->priv_data, "gpu", gpu_option.c_str(), 0);
    if (ret < 0) {
        av_strerror(ret, errbuf_, sizeof(errbuf_));
        LOG(ERROR) << "Failed to set gpu index: " << errbuf_;
        return false;
    }



    if ((ret = avcodec_open2(codec_context_, codec_, &codec_param_)) < 0) {
        av_strerror(ret, errbuf_, sizeof(errbuf_));
        av_log(NULL, AV_LOG_ERROR, "Could not open codec: %s\n", errbuf_);
        return false;
    }
    av_log(NULL, AV_LOG_INFO, "Opened codec: %d * %d\n", in_w_, in_h_);

    av_frame_ = av_frame_alloc();
    if (!av_frame_) {
        av_log(NULL, AV_LOG_ERROR, "av_frame_alloc() failed : %s\n", errbuf_);
        return false;
    }
    av_frame_->format = AV_PIX_FMT_NV12;
    av_frame_->width  = in_w_;
    av_frame_->height = in_h_;
    if ((ret = av_frame_get_buffer(av_frame_, 32)) < 0) {
        av_strerror(ret, errbuf_, sizeof(errbuf_));
        av_log(
            NULL, AV_LOG_ERROR, "av_frame_get_buffer() failed : %s\n", errbuf_);
        av_frame_free(&av_frame_);
        av_frame_ = nullptr;
        return false;
    }
    av_log(NULL, AV_LOG_INFO, "AvFrame created\n");

    // init packet
    av_init_packet(&av_packet_);

    if (in_w_ != out_w_ || in_h_ != out_h_) {
        // only for resize
        pipeline_ = std::make_shared<ImagePipeline>(
            in_w_, in_h_, out_w_, out_h_, AV_PIX_FMT_NV12);
    } else {
        pipeline_ = nullptr;
    }

    return true;
}

bool CameraEncoder::Destory() {
    if (codec_param_) {
        av_dict_free(&codec_param_);
        codec_param_ = nullptr;
    }
    if (av_frame_) {
        av_frame_free(&av_frame_);
        av_frame_ = nullptr;
    }
    if (codec_context_) {
        avcodec_free_context(&codec_context_);
        codec_context_ = nullptr;
    }
    // 额外安全保障，避免二次关闭
    avcodec_close(codec_context_);
    return true;
}

size_t CameraEncoder::Encode(
    const uint8_t* src, const size_t size, uint8_t** dst, bool* is_i_frame) {

    std::lock_guard<std::mutex> lock(mutex_);
    int w = in_w_, h = in_h_;

    // src 假设已经是 NV12 内存布局
    // av_frame_ 设置为 AV_PIX_FMT_NV12
    // av_frame_->data[0] -> Y plane
    // av_frame_->data[1] -> interleaved UV plane

    // 如果步幅和宽度匹配，可以一次性 memcpy
    if (av_frame_->linesize[0] == w && av_frame_->linesize[1] == w) {
        std::memcpy(av_frame_->data[0], src, w * h);             // Y plane
        std::memcpy(av_frame_->data[1], src + w * h, w * h / 2); // UV plane
    } else {
        // 逐行复制
        for (int i = 0; i < h; ++i) {
            std::memcpy(av_frame_->data[0] + av_frame_->linesize[0] * i,
                        src + i * w, w);
        }
        for (int i = 0; i < h / 2; ++i) {
            std::memcpy(av_frame_->data[1] + av_frame_->linesize[1] * i,
                        src + w * h + i * w, w);
        }
    }

    AVFrame* frame_to_encode = av_frame_;
    if (pipeline_) {
        pipeline_->Process(av_frame_, &frame_to_encode);
    }

    av_packet_.data = nullptr;
    av_packet_.size = 0;

    int ret;
    if ((ret = avcodec_send_frame(codec_context_, frame_to_encode)) < 0) {
        av_strerror(ret, errbuf_, sizeof(errbuf_));
        LOG(ERROR) << "Error sending frame for encoding: " << errbuf_;
        return 0;
    }

    if ((ret = avcodec_receive_packet(codec_context_, &av_packet_)) < 0) {
        av_strerror(ret, errbuf_, sizeof(errbuf_));
        LOG(ERROR) << "Error receiving packet after encoding:" << errbuf_;
        return 0;
    }

    size_t encoded_size = av_packet_.size;
    std::memcpy(data_buffer_.data(), av_packet_.data, av_packet_.size);

    if (is_i_frame) {
        *is_i_frame = (av_packet_.flags & AV_PKT_FLAG_KEY) != 0;
    }

    av_packet_unref(&av_packet_);
    *dst = data_buffer_.data();

    return encoded_size;
}

}  // namespace common
}  // namespace hil