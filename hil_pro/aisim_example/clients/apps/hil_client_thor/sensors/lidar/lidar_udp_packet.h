#ifndef LIDAR_UDP_PACKET_H
#define LIDAR_UDP_PACKET_H

#include <iostream>
#include <cstring>
#include <cinttypes>

#pragma pack(push, 1)

struct UDPHeader {
    uint8_t  m_start_packet1 = 0xEE;
    uint8_t  m_start_packet2 = 0xFF;
    uint8_t  m_version_major = 0x04;
    uint8_t  m_version_minor = 0x07;
    uint16_t m_reserved      = 0x0000;
};

struct DataHeader {
    uint8_t  m_channel_num = 0x64;
    uint8_t  m_block_num   = 0x02;
    uint8_t  m_reserved1   = 0x01;
    uint8_t  m_dis_unit    = 0x05;
    uint16_t m_reserved2   = 0x1902;
};

struct Channel {
    uint16_t m_distance = 0x0000;    // m_distance = distance/0.05, unit is mm.
    uint8_t  m_reflectivity = 0x00;  // value scope is 0 ~ 255
    uint8_t  m_reserved     = 0x00;
};

struct DataBlock {
    uint16_t m_azimuth  = 0;  // m_azimuth = azimuth * 256, unit is degree.
    uint8_t  m_reserved = 0x00;
    Channel  m_channel[100];
};

struct DataBody {
    DataBlock m_data_block[2];
    uint32_t  m_crc;
};

struct DataTime {
    uint8_t m_year;
    uint8_t m_month;
    uint8_t m_day;
    uint8_t m_hour;
    uint8_t m_minute;
    uint8_t m_second;
};

struct DataTrailer {
    // 此处有问题,导致 PandaView 识别奇偶帧异常
    uint32_t m_majic;
    uint8_t  m_reserved1[6] = {0x00, 0x00, 0x01, 0x00, 0x00, 0x00};
    uint8_t  m_parity_flag;
    uint8_t  m_reserved2[7] = {0};
    int16_t  m_motor_speed;
    uint32_t m_timestamp;
    uint8_t  m_return_mode  = 0x37;
    uint8_t  m_factory_info = 0x42;
    DataTime m_data_time;
    uint32_t m_udp_sequence;
};

// big endian
struct E2EHeader {
    uint16_t m_length = 0x8603;  // 902 , 0x0386
    uint16_t m_counter;
    uint32_t m_data_id = 0xFEEF0000;  // 0x0000EFFE
    uint32_t m_crc;
};

struct Security {
    uint8_t m_reserved[32] = {0};
};

struct LidarPacket {
    UDPHeader   m_udp_header;
    DataHeader  m_data_header;
    DataBody    m_data_body;
    DataTrailer m_data_trailer;
    E2EHeader   m_e2e_header;
    Security    m_security;
};

#pragma pack(pop)
#endif  // LIDAR_UDP_PACKET_H