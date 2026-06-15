#pragma once

#include <cstdint>

namespace radar {

// ========================
// 雷达目标类型
// ========================
enum class RadarObjectType : uint8_t {
    UNKNOWN     = 0,
    VEHICLE     = 1,
    PEDESTRIAN  = 2,
    BICYCLE     = 3,
};

// ========================
// 单个雷达目标
// ========================
#pragma pack(push, 1)
struct RadarObject {
    uint8_t  id;        // [0~31]
    uint8_t  type;      // RadarObjectType
    uint16_t reserved;  // 对齐 / 扩展

    float pos_x;        // m, 雷达坐标系
    float pos_y;        // m
    float vel_x;        // m/s
    float vel_y;        // m/s
};
#pragma pack(pop)

static_assert(sizeof(RadarObject) == 20, "RadarObject size must be 20 bytes");

// ========================
// 雷达整包数据
// ========================
#pragma pack(push, 1)
struct RadarReport {
    uint64_t timestamp_ns;   // 时间戳
    uint8_t  radar_id;       // 0: front, 1~4: corner
    uint8_t  object_num;     // 实际目标数
    uint16_t reserved;

    RadarObject objects[32]; // 固定 32 个目标
};
#pragma pack(pop)

static_assert(sizeof(RadarReport) ==
              (8 + 1 + 1 + 2 + 32 * sizeof(RadarObject)),
              "RadarReport size mismatch");

} // namespace radar