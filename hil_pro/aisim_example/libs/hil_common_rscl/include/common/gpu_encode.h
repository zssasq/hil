#pragma once

/**
 * GpuEncoder — 纯 GPU 缩放 + HEVC 硬件编码
 */

#include <vector>
#include <string>
#include <memory>

namespace hil {
namespace common {

class GpuEncoder {
 public:
    /**
     * @param src_w / src_h  输入 NV12 图像宽高
     * @param dst_w / dst_h  编码输出宽高（NPP 在 GPU 上完成缩放）
     * @param fps            帧率
     * @param gpu_id         GPU 索引（0 或 1，对应两张 RTX 4090）
     */
    GpuEncoder(
        int src_w, int src_h, int dst_w, int dst_h, int fps, int gpu_id = 0);

    ~GpuEncoder();

    // 禁止拷贝
    GpuEncoder(const GpuEncoder&) = delete;
    GpuEncoder& operator=(const GpuEncoder&) = delete;

    /**
     * 编码一帧
     *
     * @param src        CPU 端原始图像（packed，pitch = src_w 字节）
     * @param size       字节数（需 >= src_w × src_h × 3/2）
     * @param dst        [out] 指向内部输出缓冲（有效期至下次 Encode 调用）
     * @param is_i_frame [out] 是否为 IDR 关键帧
     * @return           编码字节数；0 = 当前帧暂无输出（编码器内部延迟帧）
     */
    size_t Encode(const uint8_t* src,
        size_t                   size,
        uint8_t**                dst,
        bool*                    is_i_frame = nullptr);

 private:
    class GpuEncoderImpl;

    std::unique_ptr<GpuEncoderImpl> impl;
};

}  // namespace common
}  // namespace hil