
/**
 * GpuEncoder — 纯 GPU 缩放 + HEVC 硬件编码
 *
 * 管线（全程 GPU，无中间 CPU 拷贝）：
 *
 *   CPU NV12/YUV420P ──(cudaMemcpy H2D, Pinned)──► GPU NV12(src_w×src_h)
 *              ──(NPP nppiResize, GPU)──► GPU NV12(dst_w×dst_h)
 *              ──(NVENC SDK)──► HEVC 码流
 *
 * 依赖：
 *   1. CUDA 12  (libcuda.so, libcudart.so)
 *   2. NPP      (libnppc, libnppig, libnppigeom)  — sudo apt install libnpp-dev
 *   3. NVIDIA Video Codec SDK
 *        下载: https://developer.nvidia.com/nvidia-video-codec-sdk
 *        将 SDK/Samples/NvCodec/NvEncoder/ 放到包含路径，并编译：
 *          NvEncoder.cpp
 *          NvEncoderCuda.cpp
 *
 * CMakeLists 参考：
 *   find_package(CUDAToolkit REQUIRED)
 *   target_link_libraries(... CUDA::cuda_driver CUDA::cudart CUDA::nppic
 *                             CUDA::nppig CUDA::nppigeom CUDA::nppif
 *                             nvencodeapi)
 *
 * 多卡：每个实例通过 gpu_id(0/1) 独立绑定一张 RTX 4090，
 *        可在不同线程中并发使用各自的实例。
 */

#include "common/gpu_encode.h"

#include <cstring>

#include <cuda.h>
#include <cuda_runtime.h>
#include <nppcore.h>
#include <nppi_geometry_transforms.h>
#include <nppi_data_exchange_and_initialization.h>
#include <nppi.h>
#include <nppi_color_conversion.h>
#include "NvEncoder/NvEncoderCuda.h"

namespace hil {
namespace common {

class GpuEncoder::GpuEncoderImpl {
    static void cuda_check(CUresult r, const char* expr) {
        if (r != CUDA_SUCCESS) {
            const char* s = "unknown";
            cuGetErrorString(r, &s);
            throw std::runtime_error(std::string(expr) + " failed: " + s);
        }
    }
    static void cuda_rt_check(cudaError_t e, const char* expr) {
        if (e != cudaSuccess)
            throw std::runtime_error(
                std::string(expr) + " failed: " + cudaGetErrorString(e));
    }
#define CU_CHECK(x) GpuEncoderImpl::cuda_check((x), #x)
#define CUDA_CHECK(x) GpuEncoderImpl::cuda_rt_check((x), #x)

 public:
    /**
     * @param src_w / src_h  输入 NV12 图像宽高（如 3840×2160）
     * @param dst_w / dst_h  编码输出宽高
     * @param fps            帧率
     * @param gpu_id         GPU 索引（0 或 1，对应两张 RTX 4090）
     */
    GpuEncoderImpl(
        int src_w, int src_h, int dst_w, int dst_h, int fps, int gpu_id = 0)
        : src_w_(src_w),
          src_h_(src_h),
          dst_w_(dst_w),
          dst_h_(dst_h),
          fps_(fps),
          gpu_id_(gpu_id),
          y_bytes_(static_cast<size_t>(src_w) * src_h),
          uv_bytes_(static_cast<size_t>(src_w) * src_h / 2) {
        init_cuda();
        init_nvenc();
        init_pinned();
        // 构造时将上下文绑定到当前线程，避免 Encode() 中 push/pop 开销
        CU_CHECK(cuCtxSetCurrent(cu_ctx_));
    }

    ~GpuEncoderImpl() {
        cuCtxSetCurrent(cu_ctx_);
        if (encoder_) {
            try {
                encoder_->DestroyEncoder();
            } catch (...) {
            }
            delete encoder_;
        }
        if (stream_) cuStreamDestroy(stream_);
        if (d_src_) cuMemFree(d_src_);
        if (d_dst_) cuMemFree(d_dst_);

        if (pinned_in_) cudaFreeHost(pinned_in_);
        if (pinned_out_) cudaFreeHost(pinned_out_);
        if (cu_ctx_) cuCtxDestroy(cu_ctx_);
    }

    GpuEncoderImpl(const GpuEncoderImpl&) = delete;
    GpuEncoderImpl& operator=(const GpuEncoderImpl&) = delete;

    /**
     * 编码一帧，在本次调用内完成 Upload+Resize+Encode，延迟最小。
     *
     *
     * @param nv12       CPU NV12 原始图像（packed，pitch = src_w 字节）
     * @param size       字节数（需 >= src_w × src_h × 3/2）
     * @param dst        [out] 指向内部输出缓冲（有效期至下次 Encode 调用）
     * @param is_i_frame [out] 是否为 IDR 帧
     * @return           编码字节数；0 = 当前帧暂无输出
     */
    size_t Encode(const uint8_t* nv12,
        size_t                   size,
        uint8_t**                dst,
        bool*                    is_i_frame = nullptr) {
        if (size < y_bytes_ + uv_bytes_) return 0;
        CU_CHECK(cuCtxSetCurrent(cu_ctx_));

        // ── 1. CPU → Pinned（CPU memcpy，与上一帧 GPU 操作可完全并行）────
        memcpy(pinned_in_, nv12, y_bytes_ + uv_bytes_);

        // ── 2. Pinned → GPU（异步 DMA，不阻塞 CPU）──────────────────────
        CU_CHECK(cuMemcpyHtoDAsync(
            d_src_, pinned_in_, y_bytes_ + uv_bytes_, stream_));

        // ── 3. NPP Resize（绑定 stream_，H2D 完成后 GPU 立即执行）────────
        nppSetStream(reinterpret_cast<cudaStream_t>(stream_));
        resize_yuv420_npp();

        // ── 4. 等待 H2D + NPP 完成（唯一同步点，~0.9ms）────────────────
        CU_CHECK(cuStreamSynchronize(stream_));

        // ── 5. NVENC：CopyToDeviceFrame + EncodeFrame（~1.0ms）──────────
        const NvEncInputFrame* input = encoder_->GetNextInputFrame();

        NvEncoderCuda::CopyToDeviceFrame(cu_ctx_,
            reinterpret_cast<void*>(d_dst_), static_cast<uint32_t>(dst_w_),
            reinterpret_cast<CUdeviceptr>(input->inputPtr),
            static_cast<int>(input->pitch), dst_w_, dst_h_,
            CU_MEMORYTYPE_DEVICE, input->bufferFormat, input->chromaOffsets,
            input->numChromaPlanes);

        std::vector<NvEncOutputFrame> packets;
        encoder_->EncodeFrame(packets);

        // ── 6. 取出编码结果 ───────────────────────────────────────────
        if (packets.empty() || packets[0].frame.empty()) return 0;

        const auto& pkt = packets[0];

        std::memcpy(pinned_out_, pkt.frame.data(), pkt.frame.size());

        if (is_i_frame) *is_i_frame = (pkt.pictureType == NV_ENC_PIC_TYPE_IDR);

        *dst = pinned_out_;
        return pkt.frame.size();
    }

 private:
    void resize_nv12_npp() {
        const size_t src_y_b = y_bytes_;
        const size_t dst_y_b = static_cast<size_t>(dst_w_) * dst_h_;

        // Y 平面
        NppStatus st = nppiResize_8u_C1R_Ctx(
            reinterpret_cast<const Npp8u*>(d_src_), src_w_,
            NppiSize{src_w_, src_h_}, NppiRect{0, 0, src_w_, src_h_},
            reinterpret_cast<Npp8u*>(d_dst_), dst_w_, NppiSize{dst_w_, dst_h_},
            NppiRect{0, 0, dst_w_, dst_h_}, NPPI_INTER_LINEAR, npp_stream_ctx_);
        if (st != NPP_SUCCESS)
            throw std::runtime_error(
                "NPP Y resize failed: " + std::to_string(st));

        st = nppiResize_8u_C4R_Ctx(
            reinterpret_cast<const Npp8u*>(d_src_ + src_y_b), src_w_,
            NppiSize{src_w_ / 4, src_h_ / 4},
            NppiRect{0, 0, src_w_ / 4, src_h_ / 4},
            reinterpret_cast<Npp8u*>(d_dst_ + dst_y_b), dst_w_,
            NppiSize{dst_w_ / 4, dst_h_ / 4},
            NppiRect{0, 0, dst_w_ / 4, dst_h_ / 4}, NPPI_INTER_LINEAR,
            npp_stream_ctx_);
        if (st != NPP_SUCCESS)
            throw std::runtime_error(
                "NPP UV resize failed: " + std::to_string(st));
    }

    void resize_yuv420_npp() {
        const size_t src_y_b = y_bytes_;
        const size_t dst_y_b = static_cast<size_t>(dst_w_) * dst_h_;

        // Y 平面
        NppStatus st = nppiResize_8u_C1R_Ctx(
            reinterpret_cast<const Npp8u*>(d_src_), src_w_,
            NppiSize{src_w_, src_h_}, NppiRect{0, 0, src_w_, src_h_},
            reinterpret_cast<Npp8u*>(d_dst_), dst_w_, NppiSize{dst_w_, dst_h_},
            NppiRect{0, 0, dst_w_, dst_h_}, NPPI_INTER_LINEAR, npp_stream_ctx_);
        if (st != NPP_SUCCESS)
            throw std::runtime_error(
                "NPP Y resize failed: " + std::to_string(st));

        // U / V 各自缩放
        const NppiSize s_uv  = {src_w_ / 2, src_h_ / 2};
        const NppiSize d_uv  = {dst_w_ / 2, dst_h_ / 2};
        const NppiRect s_roi = {0, 0, src_w_ / 2, src_h_ / 2};
        const NppiRect d_roi = {0, 0, dst_w_ / 2, dst_h_ / 2};

        size_t src_offset = y_bytes_;
        size_t dst_offset = dst_w_ * dst_h_;

        st = nppiResize_8u_C1R_Ctx(
            reinterpret_cast<Npp8u*>(d_src_ + src_offset), src_w_ / 2, s_uv,
            s_roi, reinterpret_cast<Npp8u*>(d_dst_ + dst_offset), dst_w_ / 2,
            d_uv, d_roi, NPPI_INTER_LINEAR, npp_stream_ctx_);
        if (st != NPP_SUCCESS)
            throw std::runtime_error(
                "NPP U resize failed: " + std::to_string(st));

        src_offset += uv_bytes_ / 2;
        dst_offset += dst_w_ * dst_h_ / 4;

        st = nppiResize_8u_C1R_Ctx(
            reinterpret_cast<Npp8u*>(d_src_ + src_offset), src_w_ / 2, s_uv,
            s_roi, reinterpret_cast<Npp8u*>(d_dst_ + dst_offset), dst_w_ / 2,
            d_uv, d_roi, NPPI_INTER_LINEAR, npp_stream_ctx_);
        if (st != NPP_SUCCESS)
            throw std::runtime_error(
                "NPP V resize failed: " + std::to_string(st));
    }

    // ── 初始化 CUDA 上下文 + 高优先级 Stream + 显存 ──────────────────
    void init_cuda() {
        CU_CHECK(cuInit(0));
        CU_CHECK(cuDeviceGet(&cu_device_, gpu_id_));

        char name[256] = {};
        cuDeviceGetName(name, sizeof(name), cu_device_);
        std::cout << "[GpuEncoder] GPU " << gpu_id_ << ": " << name << "\n";

        // SPIN：GPU 完成时 CPU 立即唤醒，无调度延迟
        CU_CHECK(cuCtxCreate(&cu_ctx_, CU_CTX_SCHED_SPIN, cu_device_));

        // 高优先级 Stream：减少 GPU 端调度等待
        int lo = 0, hi = 0;
        cuCtxGetStreamPriorityRange(&lo, &hi);
        CU_CHECK(
            cuStreamCreateWithPriority(&stream_, CU_STREAM_NON_BLOCKING, hi));

        // 初始化 NppStreamContext，将 NPP 操作绑定到 stream_
        cudaDeviceProp prop{};
        CUDA_CHECK(cudaGetDeviceProperties(&prop, gpu_id_));
        npp_stream_ctx_.hStream       = reinterpret_cast<cudaStream_t>(stream_);
        npp_stream_ctx_.nCudaDeviceId = gpu_id_;
        npp_stream_ctx_.nMultiProcessorCount = prop.multiProcessorCount;
        npp_stream_ctx_.nMaxThreadsPerMultiProcessor =
            prop.maxThreadsPerMultiProcessor;
        npp_stream_ctx_.nMaxThreadsPerBlock = prop.maxThreadsPerBlock;
        npp_stream_ctx_.nSharedMemPerBlock  = prop.sharedMemPerBlock;
        npp_stream_ctx_.nCudaDevAttrComputeCapabilityMajor = prop.major;
        npp_stream_ctx_.nCudaDevAttrComputeCapabilityMinor = prop.minor;

        // 显存（单缓冲，Y+UV 紧密排列）
        CU_CHECK(cuMemAlloc(&d_src_, y_bytes_ + uv_bytes_));
        CU_CHECK(
            cuMemAlloc(&d_dst_, static_cast<size_t>(dst_w_) * dst_h_ * 3 / 2));

        CU_CHECK(cuCtxPopCurrent(nullptr));
    }

    // ── 初始化 NVENC（HEVC 超低延迟，零额外缓冲）───────────────────
    void init_nvenc() {
        CU_CHECK(cuCtxPushCurrent(cu_ctx_));

        encoder_ = new NvEncoderCuda(cu_ctx_, dst_w_, dst_h_,
            NV_ENC_BUFFER_FORMAT_IYUV,
            /*nExtraOutputDelay=*/0);  // 零延迟：1 帧输入 → 1 个 packet

        NV_ENC_INITIALIZE_PARAMS init_params = {NV_ENC_INITIALIZE_PARAMS_VER};
        NV_ENC_CONFIG            enc_config  = {NV_ENC_CONFIG_VER};
        init_params.encodeConfig             = &enc_config;

        encoder_->CreateDefaultEncoderParams(&init_params,
            NV_ENC_CODEC_HEVC_GUID, NV_ENC_PRESET_P1_GUID,
            NV_ENC_TUNING_INFO_ULTRA_LOW_LATENCY);

        init_params.frameRateNum = static_cast<uint32_t>(fps_);
        init_params.frameRateDen = 1;
        init_params.enablePTD    = 1;

        enc_config.gopLength      = static_cast<uint32_t>(fps_);
        enc_config.frameIntervalP = 1;

        enc_config.rcParams.rateControlMode = NV_ENC_PARAMS_RC_CONSTQP;
        enc_config.rcParams.constQP         = {20, 20, 20};

        enc_config.encodeCodecConfig.hevcConfig.idrPeriod =
            static_cast<uint32_t>(fps_);

        encoder_->CreateEncoder(&init_params);
        CU_CHECK(cuCtxPopCurrent(nullptr));
    }

    // ── 初始化 Pinned Memory ─────────────────────────────────────────
    void init_pinned() {
        CUDA_CHECK(cudaSetDevice(gpu_id_));
        CUDA_CHECK(cudaHostAlloc(reinterpret_cast<void**>(&pinned_in_),
            y_bytes_ + uv_bytes_, cudaHostAllocDefault));
        CUDA_CHECK(cudaHostAlloc(reinterpret_cast<void**>(&pinned_out_),
            static_cast<size_t>(dst_w_) * dst_h_ * 3 / 2,
            cudaHostAllocDefault));
    }

 private:
    // ── 成员变量 ─────────────────────────────────────────────────────
    const int    src_w_, src_h_;
    const int    dst_w_, dst_h_;
    const int    fps_, gpu_id_;
    const size_t y_bytes_;   // src_w × src_h
    const size_t uv_bytes_;  // src_w × src_h / 2

    CUdevice         cu_device_ = 0;
    CUcontext        cu_ctx_    = nullptr;
    CUstream         stream_    = nullptr;
    NppStreamContext npp_stream_ctx_{};

    // GPU 显存（单缓冲）
    CUdeviceptr d_src_ = 0;
    CUdeviceptr d_dst_ = 0;

    uint8_t*       pinned_in_  = nullptr;
    uint8_t*       pinned_out_ = nullptr;
    NvEncoderCuda* encoder_    = nullptr;

#undef CU_CHECK
#undef CUDA_CHECK
};

GpuEncoder::GpuEncoder(
    int src_w, int src_h, int dst_w, int dst_h, int fps, int gpu_id)
    : impl(std::make_unique<GpuEncoderImpl>(
          src_w, src_h, dst_w, dst_h, fps, gpu_id)) {}

GpuEncoder::~GpuEncoder() {}

size_t GpuEncoder::Encode(
    const uint8_t* src, size_t size, uint8_t** dst, bool* is_i_frame) {
    return impl->Encode(src, size, dst, is_i_frame);
}

}  // namespace common
}  // namespace hil