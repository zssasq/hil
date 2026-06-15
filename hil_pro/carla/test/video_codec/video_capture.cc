/*
 * Copyright (C) 2021 by SenseTime Group Limited. All rights reserved.
 */
#include <fstream>  // NOLINT
#include "video_capture.hpp"
#include <iostream>

#define AD_LERROR(module) std::cerr << #module 

namespace senseAD {
namespace sensor {

bool VideoCapture::is_ffmpeg_init = false;

bool VideoCapture::Open(const std::string& filename) {
    if (!is_ffmpeg_init) {
        av_register_all();
        is_ffmpeg_init = true;
    }

    av_log_set_level(AV_LOG_QUIET);  // 设置日志级别为QUIET，即不输出日志

    ic_ = avformat_alloc_context();
    if (avformat_open_input(&ic_, filename.c_str(), NULL, NULL) > 0) {
        return false;
    }
    if (avformat_find_stream_info(ic_, NULL) < 0) {
        return false;
    }
    int video_stream_idx =
        av_find_best_stream(ic_, AVMEDIA_TYPE_VIDEO, -1, -1, NULL, 0);
    if (video_stream_idx >= 0) {
        AVStream* video_stream = ic_->streams[video_stream_idx];

        width_ = video_stream->codec->width;
        height_ = video_stream->codec->height;
        fps_ =
            video_stream->avg_frame_rate.num / video_stream->avg_frame_rate.den;

        
        std::cout << "frame_rate.num : " << video_stream->avg_frame_rate.num << ", frame_rate.den : " << video_stream->avg_frame_rate.den << std::endl;
        encoder_format_ = avcodec_get_name(video_stream->codec->codec_id);
        gop_size_ = video_stream->codec->gop_size;
    }
    return true;
}

bool VideoCapture::Read(uint8_t* data, size_t* size, bool* is_i_frame) {
    int res = av_read_frame(ic_, &pkt_);
    if (res < 0) {
        if (res != AVERROR_EOF) {
            AD_LERROR(VideoCapture) << "FFmpeg read frame failed: " << res;
        }
        av_free_packet(&pkt_);
        return false;
    }
    if (is_i_frame) {
        if (pkt_.flags & AV_PKT_FLAG_KEY) {
            *is_i_frame = true;
        } else {
            *is_i_frame = false;
        }
    }
    *size = static_cast<size_t>(pkt_.size);
    memcpy(data, pkt_.data, *size);
    av_free_packet(&pkt_);
    return true;
}

bool VideoCapture::FastSeek() {
    int ret = av_read_frame(ic_, &pkt_);
    av_free_packet(&pkt_);
    if (ret < 0) {
        if (ret != AVERROR_EOF) {
            AD_LERROR(VideoCapture) << "FFmpeg read frame failed: " << ret;
        }
        return false;
    }
    return true;
}

VideoCapture::~VideoCapture() {
    av_free_packet(&pkt_);
    avformat_close_input(&ic_);
}
}  // namespace sensor
}  // namespace senseAD
