#include "sensors/lidar/lidar_client.h"

#include <arpa/inet.h>   // for socket
#include <sys/socket.h>  // for socket
#include <unistd.h>      // for close
#include <sstream>
#include <glog/logging.h>

#include <sys/socket.h>
#include <unistd.h>

#include "sensors/lidar/lidar_utils.h"
#include "sensors/lidar/crc32.h"
#include "sensors/lidar/laser_matrix.h"

namespace {
constexpr uint32_t k_frame_packet_size = 600;
constexpr uint32_t k_frame_interval_us = 100000;
constexpr uint32_t k_frame_offset      = 30000;  // 经验值
}  // namespace

uint16_t inline convert_distance(float distance) {
    float resutlt = 1000 * distance / 5;  // 无量纲,5mm的倍数
    return static_cast<u_int16_t>(std::floor(resutlt));
}

uint8_t inline convert_reflectivity(float intensity) {
    if (intensity < 0.0f) {
        intensity = 0.0f;
    } else if (intensity > 1.0f) {
        intensity = 1.0f;
    }

    uint8_t result = static_cast<uint8_t>(std::floor(100 * intensity));
    return result;
}

std::ostream& operator<<(std::ostream&          os,
    const std::vector<asrli::LidarLaserFiring>& measurements) {
    os << "Lasers(" << measurements.size() << "):[";
    if (measurements.empty()) {
        os << "empty";
    } else {
        os << "(" << measurements.front().m_laser_id << ", "
           << measurements.back().m_laser_id << "), azimuth:("
           << measurements.front().m_azimuth << ", "
           << measurements.back().m_azimuth << ")";
    }
    os << "]";

    return os;
}

std::ostream& operator<<(std::ostream& os, const DataTime& dt) {
    os << "Datetime(" << (int)dt.m_year << "/" << std::setw(2)
       << std::setfill('0') << (int)dt.m_month << "/" << std::setw(2)
       << std::setfill('0') << (int)dt.m_day << " " << std::setw(2)
       << std::setfill('0') << (int)dt.m_hour << ":" << std::setw(2)
       << std::setfill('0') << (int)dt.m_minute << ":" << std::setw(2)
       << std::setfill('0') << (int)dt.m_second << ")";
    return os;
}

bool sleep_until(std::chrono::system_clock::time_point time_point) {
    // 自旋实现
    using namespace std::chrono;
    if (system_clock::now() >= time_point) {
        return false;
    }
    while (system_clock::now() < time_point) {
        // busy wait
    }
    return true;
}

LidarClient::LidarClient(const LidarClientConfig& config) : config_(config) {
    load_packet_config(config.param_file);
}

LidarClient::~LidarClient() { Stop(); }

bool LidarClient::Start() {
    m_sensor_log =
        std::make_unique<std::ofstream>("/tmp/cherry_aisim/lidar.csv");
    *m_sensor_log << "frame,hw_time,frame_time,send_time,data_size\n";
    running_flag_.store(true);
    thread_send_ =
        std::make_unique<std::thread>(&LidarClient::ThreadSend, this);

    return true;
}

bool LidarClient::Stop() {
    running_flag_.store(false);

    if (thread_send_ && thread_send_->joinable()) {
        thread_send_->join();
    }
    close(socket_fd_);

    return true;
}

bool LidarClient::InitNetwork() {
    socket_fd_ = socket(AF_INET, SOCK_DGRAM, 0);
    if (socket_fd_ < 0) {
        std::cerr << "Socket creation failed" << std::endl;
        return false;
    }

    memset(&server_addr_, 0, sizeof(server_addr_));
    server_addr_.sin_family = AF_INET;
    server_addr_.sin_port   = htons(config_.port);  // 设置目标端口号
    server_addr_.sin_addr.s_addr =
        inet_addr(config_.ip.c_str());  // 设置目标IP地址
    return true;
}

void LidarClient::SendUDP(const void* data, size_t buffer_size) {
    SendUDP(data, buffer_size, socket_fd_, server_addr_);
}

void LidarClient::SendUDP(const void* data,
    size_t                            bufferSize,
    int                               sockfd,
    const sockaddr_in&                serverAddr) {
    // 参数检查
    if (data == nullptr || bufferSize == 0 || sockfd < 0) {
        std::cerr << "Invalid parameters for SendUDP" << std::endl;
        return;
    }

    ssize_t sentBytes = sendto(sockfd, data, bufferSize, 0,
        (struct sockaddr*)&serverAddr, sizeof(serverAddr));

    if (sentBytes < 0) {
        std::cerr << "UDP send error: " << strerror(errno) << std::endl;
    } else if (sentBytes < static_cast<ssize_t>(bufferSize)) {
        std::cerr << "UDP send error: Only " << sentBytes << " out of "
                  << bufferSize << " bytes were sent." << std::endl;
    }
}

bool LidarClient::Push(const std::shared_ptr<assli::LidarMessage>& msg) {
    auto sim_start_us =
        (msg->m_utc_timestamp - msg->m_timestamp).time_since_epoch().count();
    uint64_t default_val = 0;
    m_sim_start.compare_exchange_strong(default_val, sim_start_us);

    if (msg->m_sequence_number == 0) {
        LOG(INFO) << "First frame, measurements size: "
                  << msg->m_measurements.size()
                  << ", sim_start_ts: " << sim_start_us;
        return false;
    }

    message_queue_.push(msg);
    return true;
}

void LidarClient::LidarMessageProcess(
    const std::shared_ptr<assli::LidarMessage>& msg, uint64_t frame_time_us) {
    // message 构造 lidar_packet
    const auto& measurements = msg->m_measurements;

    auto    frame_id    = msg->m_sequence_number;
    uint8_t parity_flag = (frame_id - 1) & 0xFF;

    LOG(INFO) << "LidarFrame(" << frame_id << "){size:" << measurements.size()
              << ", laser:" << measurements
              << ", parity_flag: " << static_cast<int>(parity_flag) << "}";

    *m_sensor_log << frame_id << "," << frame_time_us * 1000 << ","
                  << frame_time_us / 1000 << "," << frame_time_us / 1000 << ","
                  << 0 << "\n";

    // 奇偶帧的处理是连续的
    int32_t laser_offset        = 120000 * (parity_flag & 1);
    int32_t packet_const_offset = 600 * (parity_flag & 1);

    int32_t idx = 0;
    for (int pkg_id = 0; pkg_id < 600; pkg_id++) {
        ResetPack(packet_buf_);

        int32_t laser_idx_s = 200 * pkg_id + laser_offset;
        int32_t laser_idx_e = laser_idx_s + 200;

        while (idx < measurements.size() &&
               measurements[idx].m_laser_id < laser_idx_e) {
            auto&   l_firing  = measurements[idx];
            int32_t id        = l_firing.m_laser_id;
            auto    block_id  = (id - laser_idx_s) / 100;
            auto    aim_ch_id = (id - laser_idx_s) % 100;
            auto    channel_id =
                g_lasers_id_mapping[aim_ch_id + 100 * (parity_flag & 1)];

            const auto& first_return = l_firing.m_first_return;

            float intensity = first_return.m_intensity;

            auto& channel = packet_buf_.m_data_body.m_data_block[block_id]
                                .m_channel[channel_id];

            // 处理数据主体
            channel.m_distance     = convert_distance(first_return.m_distance);
            channel.m_reflectivity = convert_reflectivity(intensity);

            ++idx;
        }

        auto& azimuth = azimuth_vector[pkg_id + packet_const_offset];
        packet_buf_.m_data_body.m_data_block[0].m_azimuth = azimuth.first;
        packet_buf_.m_data_body.m_data_block[1].m_azimuth = azimuth.second;

        packet_buf_.m_data_trailer.m_majic =
            (parity_flag & 1) ? 0x004310bf : 0x390000;
        packet_buf_.m_data_trailer.m_parity_flag  = parity_flag;
        packet_buf_.m_data_trailer.m_udp_sequence = udp_sequence_;
        packet_buf_.m_data_trailer.m_motor_speed =
            motor_speed_vector[pkg_id + packet_const_offset];

        // 数据主体部分的CRC
        DataBodyCRC(packet_buf_.m_data_body);

        // 处理E2Eheader
        packet_buf_.m_e2e_header.m_counter = e2e_counter_;

        // 发送数据包
        uint32_t packet_config_id =
            pkg_id + k_frame_packet_size * (parity_flag & 1);
        // 填充packet中的时间
        auto packet_time_us =
            frame_time_us + time_offset_vector[packet_config_id];

        packet_buf_.m_data_trailer.m_timestamp =
            extractMicroseconds(packet_time_us);
        packet_buf_.m_data_trailer.m_data_time =
            convertTimestampToDataTime(packet_time_us);

        size_t bufferSize = SerializePacket(packet_buf_);
        SendUDP(&packet_buf_, sizeof(packet_buf_), socket_fd_, server_addr_);

        if (pkg_id + 1 < k_frame_packet_size) {
            if (!sleep_until(std::chrono::system_clock::time_point(
                    std::chrono::microseconds(
                        frame_time_us + time_offset_vector[pkg_id + 1])))) {
                LOG(WARNING)
                    << "Lidar packet timeout: " << frame_id << " - " << pkg_id;
            }
        }

        udp_sequence_++;
        e2e_counter_++;
    }
}

void LidarClient::ThreadSend() {
    using namespace std::chrono;
    if (!InitNetwork()) {
        return;
    }

    // wait for simulation start
    while (m_sim_start.load() == 0) {
        std::this_thread::yield();
    }

    auto next_time = system_clock::time_point(
        microseconds(m_sim_start.load()));
    auto sys_clk_now = system_clock::now();
    while (next_time < sys_clk_now)
        next_time += microseconds(k_frame_interval_us);
    std::this_thread::sleep_until(next_time);

    auto sim_start_us = m_sim_start.load();
    *m_sensor_log << -1 << "," << sim_start_us * 1000 << ","
                  << sim_start_us / 1000 << "," << sim_start_us / 1000 << ","
                  << 0 << "\n";
                  
    LOG(INFO) << "Lidar data delay: "
              << (duration_cast<microseconds>(sys_clk_now.time_since_epoch())
                         .count() -
                     m_sim_start.load());

    while (running_flag_) {
        std::shared_ptr<assli::LidarMessage> msg;
        if (message_queue_.try_pop(msg)) {
            LidarMessageProcess(
                msg, (duration_cast<microseconds>(next_time.time_since_epoch())
                             .count() - k_frame_offset));
        } else {
            LOG(INFO) << "queue is empty.";
        }

        next_time += microseconds(k_frame_interval_us);
        std::this_thread::sleep_until(next_time);
    }
}