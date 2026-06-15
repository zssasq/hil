#include "lidar_client.h"

#include <arpa/inet.h>   // for socket
#include <sys/socket.h>  // for socket
#include <unistd.h>      // for close
#include <sstream>
#include <glog/logging.h>

#include <sys/socket.h>
#include <unistd.h>

#include "lidar_utils.h"
#include "crc32.h"
#include "laser_matrix.h"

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

LidarClient::LidarClient(const LidarClientConfig& config) : config_(config) {
    load_packet_config(config.param_file);
}

LidarClient::~LidarClient() { Stop(); }

bool LidarClient::Start() {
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

bool LidarClient::Push(const assli::LidarMessage& msg) {
    if (msg.m_sequence_number == 0) {
        return false;
    }
    const std::vector<asrli::LidarLaserFiring>& measurements =
        msg.m_measurements;

    uint8_t parity_flag = (msg.m_sequence_number - 1) & 0xFF;

    LOG(INFO) << "LidarFrame(" << msg.m_sequence_number
              << "){size:" << measurements.size() << ", laser:" << measurements
              << ", parity_flag: " << static_cast<int>(parity_flag) << "}";

    ResetPack(packet_buf_);

    // 奇偶帧的处理是连续的
    int32_t laser_offset        = 120000 * (parity_flag & 1);
    int32_t packet_const_offset = 600 * (parity_flag & 1);

    int32_t idx = laser_offset;
    for (int i = 0; i < 600; i++) {
        int32_t laser_idx_s = 200 * i;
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

        auto& azimuth = azimuth_vector[i + packet_const_offset];
        packet_buf_.m_data_body.m_data_block[0].m_azimuth = azimuth.first;
        packet_buf_.m_data_body.m_data_block[1].m_azimuth = azimuth.second;

        packet_buf_.m_data_trailer.m_majic =
            (parity_flag & 1) ? 0x004310bf : 0x390000;
        packet_buf_.m_data_trailer.m_parity_flag  = parity_flag;
        packet_buf_.m_data_trailer.m_udp_sequence = udp_sequence_;
        packet_buf_.m_data_trailer.m_motor_speed =
            motor_speed_vector[i + packet_const_offset];

        // 数据主体部分的CRC
        DataBodyCRC(packet_buf_.m_data_body);

        // 处理E2Eheader
        packet_buf_.m_e2e_header.m_counter = e2e_counter_;

        //发送数据包
        {
            std::lock_guard<std::mutex> lock(queue_mutex_);
            packet_queue_.push(packet_buf_);
        }

        cond_var_.notify_one();  // 通知工作线程

        udp_sequence_++;
        e2e_counter_++;
    }

    return true;
}

void LidarClient::ThreadProcess() {
    // message 构造 lidar_packet
}

void LidarClient::ThreadSend() {
    if (!InitNetwork()) {
        return;
    }

    int                                   packet_cnt = 0;
    std::chrono::system_clock::time_point frame_time;

    constexpr uint32_t k_frame_packet_size = 600;

    while (running_flag_) {
        std::unique_lock<std::mutex> lock(queue_mutex_);
        cond_var_.wait(lock, [this] {
            return !this->packet_queue_.empty() || !this->running_flag_;
        });

        if (!packet_queue_.empty()) {
            LidarPacket packet = packet_queue_.front();  // 取队列中的第一个元素
            packet_queue_.pop();  // 移除队列中的第一个元素
            lock.unlock();  // 释放锁，避免在发送时阻塞其他线程

            uint32_t packet_id = packet_cnt % k_frame_packet_size;
            uint32_t frame_id  = packet_cnt / k_frame_packet_size;

            uint32_t packet_config_id =
                packet_id +
                k_frame_packet_size * (packet.m_data_trailer.m_parity_flag & 1);

            if (packet_id == 0) {
                frame_time = std::chrono::system_clock::now();
            }

            // 填充packet中的时间
            auto packet_time =
                frame_time +
                std::chrono::microseconds(time_offset_vector[packet_config_id]);
            auto packet_time_us =
                std::chrono::duration_cast<std::chrono::microseconds>(
                    packet_time.time_since_epoch())
                    .count();

            packet.m_data_trailer.m_timestamp =
                extractMicroseconds(packet_time_us);
            packet.m_data_trailer.m_data_time =
                convertTimePointToDataTime(packet_time);

            LOG(INFO) << "packet_time(us) = " << packet_time_us
                      << ", frame_id = " << frame_id
                      << ",packed_id = " << packet_id;

            LOG(INFO) << packet.m_data_trailer;

            size_t bufferSize = SerializePacket(packet);

            SendUDP(&packet, sizeof(packet), socket_fd_, server_addr_);
            packet_cnt++;

            auto time_step = (packet_id + 1 < k_frame_packet_size)
                                 ? time_offset_vector[packet_id + 1]
                                 : 100000;
            auto next_packet_time =
                frame_time + std::chrono::microseconds(time_step);

            std::this_thread::sleep_until(next_packet_time);
        } else {
            LOG(INFO) << "queue is empty.";
        }
    }
}