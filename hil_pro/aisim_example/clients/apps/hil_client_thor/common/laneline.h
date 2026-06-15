#pragma once

#include <cstdint>
#include <vector>
#include <cmath>
#include <queue>
#include <algorithm>

namespace hil {
namespace common {

// 2D 坐标点
struct Point2D {
    double x;
    double y;

    constexpr Point2D(double x_, double y_) noexcept : x(x_), y(y_) {}
};

constexpr inline Point2D operator-(
    const Point2D& a, const Point2D& b) noexcept {
    return {a.x - b.x, a.y - b.y};
}

constexpr inline bool operator==(const Point2D& a, const Point2D& b) noexcept {
    return a.x == b.x && a.y == b.y;
}

double inline dot(const Point2D& a, const Point2D& b) {
    return a.x * b.x + a.y * b.y;
}

double inline norm(const Point2D& a) { return std::hypot(a.x, a.y); }

Point2D inline normalize(const Point2D& a) {
    double n = norm(a);
    return (n < 1e-6) ? Point2D{0, 0} : Point2D{a.x / n, a.y / n};
}

double inline distance_square(const Point2D& p1, const Point2D& p2) {
    return (p1.x - p2.x) * (p1.x - p2.x) + (p1.y - p2.y) * (p1.y - p2.y);
};

struct LaneLineProp {
    uint64_t line_color       = 0;
    uint64_t line_type        = 1;
    uint8_t  edge_type        = 0;
    uint64_t line_width       = 15;
    uint64_t lane_width_left  = 0;
    uint64_t lane_width_right = 0;
};

// 最终使用的逻辑车道线
struct LaneLine {
    std::uint64_t temp_id;  // 在单帧内唯一的ID
    int logical_id = -1;  // 新的逻辑ID: 0=左一, 1=右一, 2=左二, 5=右二 ...
    std::uint64_t        original_id;  // 原始ID，用于调试
    std::vector<Point2D> points;
    std::vector<double>  poly_coeffs;
    double predicted_y_at_far_x;  // 在远方X点的预测Y值，用于稳定排序
    LaneLineProp props;

    float dist_to_left_bumper;
    float dist_to_rigth_bumper;
};

bool inline operator==(const LaneLine& a, const LaneLine& b) {
    return a.points.size() == b.points.size() &&
           std::equal(a.points.begin(), a.points.end(), b.points.begin(),
               b.points.end(), [](const auto& p1, const auto& p2) {
                   return p1.x == p2.x && p1.y == p2.y;
               });
}

bool isNeighbor(const Point2D& a, const Point2D& b);

std::vector<std::vector<int>> clusterVirtualBoundaries(
    const std::vector<Point2D>& pts);

Point2D pcaDirection(const std::vector<Point2D>& pts);

std::vector<Point2D> sortAlongBoundary(
    const std::vector<Point2D>& pts, const Point2D& dir);

std::vector<std::vector<Point2D>> extractVirtualBoundaries(
    const std::vector<Point2D>& obstacles);

/**
 * 处理线条的几何关系，包括拼接，点去重
 */
std::vector<LaneLine> FilterLaneLines(const std::vector<LaneLine>& lanelines);

/**
 * 为车道线分配id
 */
void AssignLaneLineIds(std::vector<LaneLine>& lanelines);

}  // namespace common

}  // namespace hil
