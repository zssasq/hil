#include "sensors/lidar/lidar_utils.h"

#include <chrono>

namespace {
constexpr size_t k_e2e_crc_size =
    sizeof(LidarPacket) - sizeof(Security) - sizeof(E2EHeader::m_crc);

constexpr LidarPacket k_packet_init = {};
}  // namespace

// 序列化相关
// 函数：将小端字节序转换为大端字节序
void toBigEndian(uint16_t* value) {
    *value = (value[0] >> 8) | (value[0] << 8);
}

void toBigEndian(uint32_t* value) {
    *value = (value[0] >> 24) | ((value[0] & 0x00FF0000) >> 8) |
             ((value[0] & 0x0000FF00) << 8) | (value[0] << 24);
}

uint16_t toBigEndian(uint16_t value) { return (value >> 8) | (value << 8); }

uint32_t toBigEndian(uint32_t value) {
    return ((value & 0xFF) << 24) | ((value & 0xFF00) << 8) |
           ((value & 0xFF0000) >> 8) | ((value & 0xFF000000) >> 24);
}

void convertToBigEndian(E2EHeader& header) {
    header.m_length  = toBigEndian(header.m_length);
    header.m_counter = toBigEndian(header.m_counter);
    header.m_data_id = toBigEndian(header.m_data_id);
    header.m_crc     = toBigEndian(header.m_crc);
}

void E2EHeaderCRC(LidarPacket& packet) {
    const uint8_t* start      = reinterpret_cast<const uint8_t*>(&packet);
    packet.m_e2e_header.m_crc = calculate_crc32p4(start, k_e2e_crc_size, 0, 1);
}

void DataBodyCRC(DataBody& data_body) {
    size_t         total_size = sizeof(DataBlock) * 2;
    const uint8_t* start =
        reinterpret_cast<const uint8_t*>(data_body.m_data_block);
    data_body.m_crc = calculate_crc32(start, total_size);
}

size_t SerializePacket(LidarPacket& packet) {
    toBigEndian(&packet.m_e2e_header.m_counter);
    E2EHeaderCRC(packet);
    toBigEndian(&packet.m_e2e_header.m_crc);
    return sizeof(packet);
}

int64_t getNowTimeUs() {
    // 获取微秒部分
    auto    now      = std::chrono::system_clock::now();
    auto    duration = now.time_since_epoch();
    int64_t microseconds =
        std::chrono::duration_cast<std::chrono::microseconds>(duration).count();
    return microseconds;
}

int32_t getMicrosecond(const int64_t& timestamp) {
    int32_t mircosecond = timestamp % 1000000;
    return mircosecond;
}

// 函数：从时间戳中截取微秒部分
uint32_t extractMicroseconds(uint64_t timestamp_us) {
    // 使用模运算截取最后6位数字（即微秒部分）
    return timestamp_us % 1000000;
}

// 时间相关， UTC Time
DataTime convertTimestampToDataTime(uint64_t timestamp_us) {
    using namespace std::chrono;
    microseconds us(timestamp_us);

    time_t   utc_seconds = duration_cast<seconds>(us).count();
    std::tm* utc_tm      = std::gmtime(&utc_seconds);

    DataTime data_time;
    data_time.m_year = utc_tm->tm_year;  // tm_year是从1900年开始的年数
    data_time.m_month = utc_tm->tm_mon + 1;  // tm_mon是从0开始的月份（0-11）
    data_time.m_day    = utc_tm->tm_mday;  // tm_mday是日期（1-31）
    data_time.m_hour   = utc_tm->tm_hour;  // tm_hour是小时（0-23）
    data_time.m_minute = utc_tm->tm_min;   // tm_min是分钟（0-59）
    data_time.m_second = utc_tm->tm_sec;   // tm_sec是秒数（0-59）

    return data_time;
}

DataTime convertTimePointToDataTime(
    const std::chrono::system_clock::time_point& t) {
    DataTime    data_time;
    std::time_t time = std::chrono::system_clock::to_time_t(t);
    // 转换为本地时间
    std::tm* local_time = std::localtime(&time);
    data_time.m_year = local_time->tm_year;  // tm_year是从1900年开始的年数
    data_time.m_month =
        local_time->tm_mon + 1;  // tm_mon是从0开始的月份（0-11）
    data_time.m_day    = local_time->tm_mday;  // tm_mday是日期（1-31）
    data_time.m_hour   = local_time->tm_hour;  // tm_hour是小时（0-23）
    data_time.m_minute = local_time->tm_min;   // tm_min是分钟（0-59）
    data_time.m_second = local_time->tm_sec;   // tm_sec是秒数（0-59）

    return data_time;
}

void ResetPack(LidarPacket& pack) {
    std::memcpy(&pack, &k_packet_init, sizeof(pack));
}

std::ostream& operator<<(std::ostream& os, const DataTrailer& d) {
    os << "DataTime{" << static_cast<int>(d.m_data_time.m_year) << std::setw(2)
       << std::setfill('0') << static_cast<int>(d.m_data_time.m_month)
       << std::setw(2) << std::setfill('0')
       << static_cast<int>(d.m_data_time.m_day) << " " << std::setw(2)
       << std::setfill('0') << static_cast<int>(d.m_data_time.m_hour) << ":"
       << std::setw(2) << std::setfill('0')
       << static_cast<int>(d.m_data_time.m_minute) << ":" << std::setw(2)
       << std::setfill('0') << static_cast<int>(d.m_data_time.m_second) << "."
       << static_cast<int>(d.m_timestamp) << "}";
    return os;
}