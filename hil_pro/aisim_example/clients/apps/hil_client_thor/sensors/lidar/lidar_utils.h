
#ifndef LIDAR_UTILS_H
#define LIDAR_UTILS_H

#include <iostream>
#include <chrono>
#include <iomanip>

#include "sensors/lidar/lidar_udp_packet.h"
#include "sensors/lidar/crc32.h"

void toBigEndian(uint16_t* value);
void toBigEndian(uint32_t* value);

uint16_t toBigEndian(uint16_t value);

uint32_t toBigEndian(uint32_t value);

void convertToBigEndian(E2EHeader& header);

void E2EHeaderCRC(LidarPacket& packet);

void DataBodyCRC(DataBody& data_body);

size_t SerializePacket(LidarPacket& packet);

void ResetPack(LidarPacket& pack);

template <typename T>
void printByteStream(const T& obj) {
    const unsigned char* bytes = reinterpret_cast<const unsigned char*>(&obj);
    size_t               size  = sizeof(obj);

    std::cout << "Byte stream (hex): ";
    for (size_t i = 0; i < size; ++i) {
        std::cout << std::hex << std::setw(2) << std::setfill('0')
                  << (int)bytes[i] << " ";
    }
    std::cout << std::endl;
}

template <typename T>
void print_stream(std::ostream& os, const T& data) {
    size_t total_size = sizeof(T);
    os << " totaol_size:" << total_size << ", type:" << typeid(data).name()
       << std::endl;
    // 获取Data的起始地址
    const uint8_t* start = reinterpret_cast<const uint8_t*>(&data);

    // 提取需要校验的字节
    std::vector<uint8_t> bytes(start, start + total_size);
    os << std::hex;
    for (size_t i = 0; i < bytes.size(); ++i) {
        os << std::setw(2) << std::setfill('0') << static_cast<int>(bytes[i]);
        if ((i + 1) % 32 == 0) {
            os << std::endl;
        }
    }

    os << std::dec;
}

int32_t getMicrosecond(const int64_t& timestamp);

int64_t getNowTimeUs();

uint32_t extractMicroseconds(uint64_t timestamp_us);

DataTime convertTimestampToDataTime(uint64_t timestamp_us);
DataTime convertTimePointToDataTime(
    const std::chrono::system_clock::time_point& time);

// utils

std::ostream& operator<<(std::ostream& os, const DataTrailer& d);

#endif  // LIDAR_UTILS_H