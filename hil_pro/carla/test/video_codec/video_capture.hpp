/*
 * Copyright (C) 2021 by SenseTime Group Limited. All rights reserved.
 * Wu Wenyao <wuwenyao@senseauto.com>
 */

#pragma once

extern "C" {
#include <libavutil/common.h>
#include <libavformat/avformat.h>
}
#include <string>
#include <vector>
#include <memory>

namespace senseAD {
namespace sensor {

class VideoCapture {
 public:
    virtual ~VideoCapture();
    bool Open(const std::string& filename);
    uint64_t GetWidth() { return width_; }
    uint64_t GetHeight() { return height_; }
    uint64_t GetFps() { return fps_; }
    int GetGopSize() { return gop_size_; }
    std::string GetEncoderFormat() { return encoder_format_; }
    // memory is alloc inside and user should call FreeData after use
    // data out is gpu memory
    bool Read(char** data);

    // read CPU data
    bool Read(uint8_t* data, size_t* size, bool* is_i_frame);

    bool FastSeek();

    static bool is_ffmpeg_init;

 private:
    uint64_t width_ = 0;
    uint64_t height_ = 0;
    float fps_ = 0;
    int gop_size_ = -1;
    std::string encoder_format_;
    AVFormatContext* ic_ = NULL;
    AVPacket pkt_ = {0};
};
}  // namespace sensor
}  // namespace senseAD
