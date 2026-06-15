#ifndef CRC32_TABLE_H
#define CRC32_TABLE_H

#include <cstdint>
#include <vector>

// 计算CRC32校验值
uint32_t calculate_crc32(const uint8_t* data, size_t len);

// 计算CRC32校验值
uint32_t calculate_crc32(const std::vector<uint8_t>& data);

uint32_t calculate_crc32p4(
    const uint8_t* data, uint32_t len, uint32_t start_val, bool is_first_call);

uint32_t CRC32_2(uint32_t data);

#endif  // CRC32_TABLE_H