#pragma once
#ifndef LASER_MATRIX_H
#define LASER_MATRIX_H

#include <iostream>
#include <vector>
#include <utility>
#include <fstream>

constexpr static size_t k_lasers_cnt       = 240000;
constexpr static size_t k_packet_conf_cnt  = 1200;
constexpr static size_t k_channel_conf_cnt = 200;

std::vector<std::pair<uint16_t, uint16_t>> azimuth_vector;

std::vector<int16_t> motor_speed_vector;

std::vector<int64_t> time_offset_vector;

std::vector<int32_t> laser_id_vector;

constexpr static std::array<uint32_t, k_channel_conf_cnt> g_lasers_id_mapping =
    {
        // even frame id mapping(100):
        0, 1, 6, 7, 16, 17, 21, 22, 97, 99, 31, 38, 48, 53, 64, 69, 86, 8, 32,
        37, 47, 54, 67, 70, 84, 85, 3, 10, 18, 26, 95, 4, 9, 20, 23, 98, 33, 42,
        50, 57, 68, 75, 83, 92, 34, 35, 49, 52, 76, 77, 91, 94, 2, 5, 19, 11,
        14, 25, 30, 36, 43, 51, 60, 65, 78, 82, 93, 39, 46, 56, 61, 72, 73, 79,
        87, 90, 12, 13, 27, 28, 15, 24, 29, 96, 40, 41, 55, 58, 59, 63, 66, 80,
        81, 44, 45, 62, 71, 74, 88, 89,
        // odd  frame id mapping(100):
        0, 1, 6, 7, 16, 17, 21, 22, 97, 99, 31, 38, 48, 53, 64, 69, 86, 8, 32,
        37, 47, 54, 67, 70, 84, 85, 3, 10, 18, 26, 95, 4, 9, 20, 23, 98, 33, 42,
        50, 57, 68, 75, 83, 92, 34, 35, 49, 52, 76, 77, 91, 94, 2, 5, 19, 11,
        14, 25, 30, 36, 43, 51, 60, 65, 78, 82, 93, 39, 46, 56, 61, 72, 73, 79,
        87, 90, 12, 13, 27, 28, 15, 24, 29, 96, 40, 41, 55, 58, 59, 63, 66, 80,
        81, 44, 45, 62, 71, 74, 88, 89};

// 函数：读取 CSV 文件并提取指定列的数据
void load_packet_config(const std::string& filename) {
    std::ifstream file(filename);

    if (!file.is_open()) {
        std::cerr << "无法打开文件: " << filename << std::endl;
        return;
    }

    azimuth_vector.reserve(k_packet_conf_cnt);
    time_offset_vector.reserve(k_packet_conf_cnt);
    motor_speed_vector.reserve(k_packet_conf_cnt);

    std::string line;
    std::string cell;

    // 跳过表头
    std::getline(file, line);

    // 读取数据
    while (std::getline(file, line)) {
        std::istringstream       ss(line);
        std::vector<std::string> columns;

        while (std::getline(ss, cell, ',')) {
            columns.push_back(cell);
        }

        // 检查列数是否足够
        if (columns.size() >= 4) {
            azimuth_vector.push_back(
                {std::stoi(columns[0]), std::stoi(columns[1])});
            motor_speed_vector.push_back(std::stoi(columns[2]));  // 第3列
            time_offset_vector.push_back(std::stoi(columns[3]));  // 第4列
        }
    }

    file.close();

    assert(azimuth_vector.size() == 1200);
    assert(motor_speed_vector.size() == 1200);
    assert(time_offset_vector.size() == 1200);
}

#endif