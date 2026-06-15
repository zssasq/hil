#pragma once

#include <memory>
#include <thread>
#include <atomic>
#include <chrono>
#include <cstring>
#include <tbb/concurrent_queue.h>

#include <example/sensors/async_camera_rscl/interface/async_camera_sensor_messages.h>

namespace example::sensors::async_camera_rscl {

/**
 * @brief RSCL sender class for encoding and publishing camera images
 *
 * This class handles image encoding and message publishing in a separate
 * compilation unit to avoid include file version conflicts.
 */
class RsclSender {
 public:
    struct Config {
        uint32_t    width;
        uint32_t    height;
        uint32_t    src_width;
        uint32_t    src_height;
        std::string topic;
        std::string name;
    };

    RsclSender(const Config& config);
    ~RsclSender();

    // Non-copyable
    RsclSender(const RsclSender&) = delete;
    RsclSender& operator=(const RsclSender&) = delete;

    /**
     * @brief Start the send thread worker
     *
     * @param update_interval Update interval for sending
     * @param simulation_start_time Reference to simulation start time
     */
    void Start(std::chrono::microseconds update_interval,
        std::atomic_uint64_t&            simulation_start_time);

    void NotifyStart(uint64_t start_time);

    /**
     * @brief Stop the send thread and wait for it to finish
     */
    void Stop();

    // struct example::sensors::async_camera_rscl::interface::ColorImageMessage

    void Publish(const interface::ColorImageMessage& img_msg);

    /**
     * @brief Encode and queue a message for sending
     *
     * @param image_msg The color image message to encode and send
     */
    void AsyncPublish(
        const std::shared_ptr<interface::ColorImageMessage>& img_msg);

    /**
     * @brief Get the number of queued messages (for logging/debugging)
     */
    size_t GetQueueSize() const;

 private:
    class RsclSenderImpl;

    std::unique_ptr<RsclSenderImpl> m_impl;

    // std::shared_ptr<senseAD::rscl::Publisher<ZImage>> m_publisher;

    // std::shared_ptr<hil::common::CameraEncoder> m_encoder;
    // tbb::concurrent_queue<std::shared_ptr<ZMessage>> m_message_queue;
    // std::unique_ptr<std::thread> m_send_thread;
    // std::atomic<bool> m_stop_flag{false};
    // Config m_config;
};

}  // namespace example::sensors::async_camera_rscl
