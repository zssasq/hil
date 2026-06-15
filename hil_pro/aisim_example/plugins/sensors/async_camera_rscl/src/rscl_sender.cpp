#include <example/sensors/async_camera_rscl/rscl_sender.h>

#include <example/sensors/async_camera_rscl/interface/async_camera_sensor_messages.h>

#include "common/camera_encode.h"
#include "common/utils.h"

#include <thread>
#include <random>
#include <chrono>
#include <cstring>
#include <fstream>
#include <iostream>
#include <mutex>
#include <condition_variable>

#include "ad_rscl/ad_rscl.h"
#include "ad_msg_idl/std_msgs/raw_data.capnp.h"

namespace example::sensors::async_camera_rscl {

namespace {
constexpr static uint64_t      k_simulation_start_init = 0;
constexpr static int k_send_offset_max       = 4000;

inline std::shared_ptr<senseAD::rscl::Node> GetNodeInstance() {
    static std::shared_ptr<senseAD::rscl::Node> node = []() {
        auto  rscl_rt = senseAD::rscl::Runtime::Instance();
        int   argc    = 1;
        char* argv[]  = {"rscl_async_camera"};
        rscl_rt->Init(argc, argv);
        return rscl_rt->CreateNode("sim_camera");
    }();
    return node;
}

template <typename T>
std::shared_ptr<senseAD::rscl::Publisher<T>> CreatePublisher(
    const std::string& topic) {
    auto                         node = GetNodeInstance();
    senseAD::rscl::PublisherConf conf;
    // conf.set_disable_cross_system(false);
    return node->CreatePublisher<T>(topic, conf);
}

}  // namespace

class RsclSender::RsclSenderImpl {
 public:
    RsclSenderImpl(const RsclSender::Config& config);
    ~RsclSenderImpl();

    void Start(std::chrono::microseconds update_interval,
        std::atomic_uint64_t&            simulation_start_time);

    void Stop();

    void Publish(const interface::ColorImageMessage& img_msg);

    void AsyncPublish(
        const std::shared_ptr<interface::ColorImageMessage>& img_msg);

    size_t GetQueueSize() const;

    void NotifyStart(uint64_t start_time) {
        {
            std::lock_guard<std::mutex> lock(m_mutex);
            m_sim_start_time = start_time;
        }
        m_cv.notify_one();
    }

 private:
    void SendThreadWorker(std::chrono::microseconds update_interval,
        std::atomic_uint64_t&                       simulation_start_time);

 private:
    using ZImage   = senseAD::msg::std_msgs::CameraEncodedStruct;
    using ZMessage = SendMsg<ZImage>;

    std::shared_ptr<senseAD::rscl::Publisher<ZImage>> m_publisher;

    // std::shared_ptr<hil::common::CameraEncoder>      m_encoder;
    tbb::concurrent_queue<std::shared_ptr<interface::ColorImageMessage>>
                                   m_message_queue;
    std::unique_ptr<std::thread>   m_send_thread;
    std::atomic<bool>              m_stop_flag{false};
    RsclSender::Config             m_config;
    std::unique_ptr<std::ofstream> m_sensor_log;
    
    std::optional<uint64_t> m_sim_start_time;
    std::condition_variable m_cv;
    std::mutex m_mutex;
};

RsclSender::RsclSenderImpl::RsclSenderImpl(const RsclSender::Config& config)
    : m_config(config) {
    // m_encoder = std::make_shared<hil::common::CameraEncoder>(
    //     config.src_width, config.src_height, config.width, config.height);
    m_publisher = CreatePublisher<ZImage>(config.topic);

    std::string log_filename =
        fmt::format("/tmp/cherry_aisim/{}.csv", config.name);

    m_sensor_log = std::make_unique<std::ofstream>(log_filename);
    *m_sensor_log << "frame,hw_time,frame_time,send_time,data_size\n";

    // Start();
}

RsclSender::RsclSenderImpl::~RsclSenderImpl() { Stop(); }

void RsclSender::RsclSenderImpl::AsyncPublish(
    const std::shared_ptr<interface::ColorImageMessage>& img_msg) {
    m_message_queue.push(img_msg);
}

void RsclSender::RsclSenderImpl::Start(
    std::chrono::microseconds update_interval,
    std::atomic_uint64_t&     simulation_start_time) {
    m_stop_flag.store(false);
    m_send_thread =
        std::make_unique<std::thread>(&RsclSenderImpl::SendThreadWorker, this,
            update_interval, std::ref(simulation_start_time));
}

void RsclSender::RsclSenderImpl::Stop() {
    m_stop_flag.store(true);
    if (m_send_thread && m_send_thread->joinable()) {
        m_send_thread->join();
        m_send_thread.reset();
    }
}

size_t RsclSender::RsclSenderImpl::GetQueueSize() const {
    return m_message_queue.unsafe_size();
}

void RsclSender::RsclSenderImpl::SendThreadWorker(
    std::chrono::microseconds update_interval,
    std::atomic_uint64_t&     simulation_start_time) {
    // Wait for simulation started
    {
        std::unique_lock<std::mutex> lock(m_mutex);
        m_cv.wait(lock, [this] {
            return m_sim_start_time.has_value() ||
                    m_stop_flag.load(std::memory_order_acquire);
        });
        if (m_stop_flag.load(std::memory_order_acquire)) {
            return;
        }
        lock.unlock();
    }

    auto next_time = std::chrono::system_clock::time_point(
        std::chrono::microseconds(*m_sim_start_time + 50000));

    // delay 1 frame
    std::this_thread::sleep_until(next_time);

    std::shared_ptr<interface::ColorImageMessage> message;
    while (!m_stop_flag.load()) {
        // std::shared_ptr<ZMessage> message;

        if (m_message_queue.try_pop(message)) {
            Publish(*message);
        }
        next_time += update_interval;
        std::this_thread::sleep_until(next_time);
    }
}

void RsclSender::RsclSenderImpl::Publish(
    const interface::ColorImageMessage& img_msg) {
    // Build message
    auto msg     = std::make_shared<ZMessage>();
    auto builder = msg->MsgBuilder();

    builder.setVideoFormat(6);
    builder.setFrameType(img_msg.m_frame_type);

    builder.setDataSize(img_msg.m_data.size());
    builder.initData(img_msg.m_data.size());

    // Copy encoded data
    auto data_array = builder.getData();
    std::memcpy(
        data_array.begin(), img_msg.m_data.data(), img_msg.m_data.size());

    auto header = builder.getHeader();
    header.setFrameId("camera");
    header.setSeq(img_msg.m_sequence_number);
    // header.getTime().setNanoSec(img_msg.m_timestamp.count() * 1000);
    // auto send_time = img_msg.m_timestamp.count() * 1000 + 30000000;
    auto send_time = hil::common::GetCurrentTimeNs();
    auto exposure_time = img_msg.m_timestamp.count() * 1000 + 10000000;
    header.getTime().setNanoSec(exposure_time);
    builder.setFrameStartTime(exposure_time);

    builder.setSendTime(send_time);
    builder.setFrameTime(exposure_time + 21000000);

    m_publisher->Publish(msg);

    *m_sensor_log << builder.getHeader().getSeq() << ","
                  << builder.getHeader().getTime().getNanoSec() << ","
                  << send_time / 1000000 << "," << send_time / 1000000 << ","
                  << 0 << "\n";
}

RsclSender::RsclSender(const Config& config)
    : m_impl(std::make_unique<RsclSenderImpl>(config)) {}

RsclSender::~RsclSender() { Stop(); }

void RsclSender::AsyncPublish(
    const std::shared_ptr<interface::ColorImageMessage>& img_msg) {
    m_impl->AsyncPublish(img_msg);
}

void RsclSender::Start(std::chrono::microseconds update_interval,
    std::atomic_uint64_t&                        simulation_start_time) {
    m_impl->Start(update_interval, simulation_start_time);
}

void RsclSender::NotifyStart(uint64_t start_time){
    m_impl->NotifyStart(start_time);
}

void RsclSender::Stop() { m_impl->Stop(); }

void RsclSender::Publish(const interface::ColorImageMessage& img_msg) {
    m_impl->Publish(img_msg);
}

size_t RsclSender::GetQueueSize() const { return m_impl->GetQueueSize(); }

}  // namespace example::sensors::async_camera_rscl
