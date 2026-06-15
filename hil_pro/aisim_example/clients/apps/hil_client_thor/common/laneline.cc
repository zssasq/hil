
#include "common/laneline.h"

#include <unordered_map>
#include <list>

#include <Eigen/Dense>
#include <glog/logging.h>

namespace hil {
namespace common {

namespace {
constexpr double MIN_NEIGHBOR_DIST = 0.0;
constexpr double MAX_NEIGHBOR_DIST = 5.0;
// 在车前方1米处进行预测，可调整(越近越准)
constexpr double FAR_X_PREDICTION = 1.0;

}  // namespace

bool isNeighbor(const Point2D& a, const Point2D& b) {
    double d = norm(a - b);
    return d > MIN_NEIGHBOR_DIST && d < MAX_NEIGHBOR_DIST;
}

std::vector<std::vector<int>> clusterVirtualBoundaries(
    const std::vector<Point2D>& pts) {
    int                           N = pts.size();
    std::vector<bool>             visited(N, false);
    std::vector<std::vector<int>> clusters;

    for (int i = 0; i < N; ++i) {
        if (visited[i]) continue;

        std::vector<int> cluster;
        std::queue<int>  q;
        q.push(i);
        visited[i] = true;

        while (!q.empty()) {
            int u = q.front();
            q.pop();
            cluster.push_back(u);

            for (int v = 0; v < N; ++v) {
                if (visited[v]) continue;
                if (!isNeighbor(pts[u], pts[v])) continue;

                // 前向约束（车辆坐标系：x forward）
                // Point2D d = normalize(pts[v] - pts[u]);
                // if (d.x < 0.6) continue;   // ~53°

                visited[v] = true;
                q.push(v);
            }
        }

        if (cluster.size() >= 3) clusters.push_back(cluster);
    }
    return clusters;
}

Point2D pcaDirection(const std::vector<Point2D>& pts) {
    double mx = 0, my = 0;
    for (auto& p : pts) {
        mx += p.x;
        my += p.y;
    }
    mx /= pts.size();
    my /= pts.size();

    double sxx = 0, sxy = 0, syy = 0;
    for (auto& p : pts) {
        double dx = p.x - mx;
        double dy = p.y - my;
        sxx += dx * dx;
        sxy += dx * dy;
        syy += dy * dy;
    }

    double theta = 0.5 * std::atan2(2 * sxy, sxx - syy);
    return {std::cos(theta), std::sin(theta)};
}

std::vector<Point2D> sortAlongBoundary(
    const std::vector<Point2D>& pts, const Point2D& dir) {
    std::vector<Point2D> sorted = pts;
    std::sort(
        sorted.begin(), sorted.end(), [&](const Point2D& a, const Point2D& b) {
            return dot(a, dir) < dot(b, dir);
        });
    return sorted;
}

std::vector<std::vector<Point2D>> extractVirtualBoundaries(
    const std::vector<Point2D>& obstacles) {
    std::vector<std::vector<Point2D>> boundaries;

    auto clusters = clusterVirtualBoundaries(obstacles);

    for (auto& idxs : clusters) {
        std::vector<Point2D> pts;
        for (int i : idxs) pts.push_back(obstacles[i]);

        // 仅用于排序
        Point2D dir = pcaDirection(pts);

        // 有序 polyline
        boundaries.push_back(sortAlongBoundary(pts, dir));
    }
    return boundaries;
}

std::vector<double> polyfit(const std::vector<Point2D>& points, int degree) {
    if (points.size() <= static_cast<size_t>(degree)) {
        // 点的数量必须大于多项式的阶数才能进行有意义的拟合
        LOG(INFO) << "Error: Not enough points to fit a polynomial of degree "
                  << degree;
        return {};
    }
    int num_points = points.size();
    int num_coeffs = degree + 1;
    // 构建范德蒙德矩阵 (Vandermonde matrix) A 和 y 值向量 b
    Eigen::MatrixXd A(num_points, num_coeffs);
    Eigen::VectorXd b(num_points);
    for (int i = 0; i < num_points; ++i) {
        double x_pow = 1.0;
        for (int j = 0; j < num_coeffs; ++j) {
            A(i, j) = x_pow;
            x_pow *= points[i].x;
        }
        b(i) = points[i].y;
    }

    // 使用 Eigen 的 QR 分解求解最小二乘问题 Ac = b，数值稳定性高
    Eigen::VectorXd coeffs = A.householderQr().solve(b);
    // 将 Eigen::VectorXd 转换为 std::vector<double>
    std::vector<double> result(coeffs.data(), coeffs.data() + coeffs.size());
    return result;
}

double polyeval(const std::vector<double>& coeffs, double x) {
    // Handle the case of an empty coefficient vector.
    if (coeffs.empty()) {
        return 0.0;
    }

    // Horner's method: start from the highest degree coefficient and work
    // backwards. The result is accumulated in 'result'. Example: c_3*x^3 +
    // c_2*x^2 + c_1*x + c_0  =>  ((c_3*x + c_2)*x + c_1)*x + c_0
    double result = 0.0;
    for (int i = coeffs.size() - 1; i >= 0; --i) {
        result = result * x + coeffs[i];
    }
    return result;
}

std::vector<LaneLine> FilterLaneLines(const std::vector<LaneLine>& lanelines) {
    // ======================= 2. 按原始ID分组 =======================
    std::unordered_map<std::uint64_t, std::vector<LaneLine>> grouped_segments;
    for (const auto& seg : lanelines) {
        grouped_segments[seg.original_id].push_back(seg);
    }

    // ======================= 3. 几何拼接与逻辑车道线构建
    // =======================
    std::vector<LaneLine> stitched_lanes;
    std::uint64_t         temp_id_counter = 0;
    const double          STITCHING_TOLERANCE_SQUARED =
        0.01;  // 拼接容忍度，例如10cm (0.1m * 0.1m)

    for (auto& [origin_id, segments_with_same_id] : grouped_segments) {
        std::vector<bool> merge_status(segments_with_same_id.size(), false);

        // 对同一ID下的所有片段进行拼接尝试
        for (size_t i = 0; i < segments_with_same_id.size(); ++i) {
            if (merge_status[i]) continue;

            // 开始一个新的逻辑车道线构建
            std::list<Point2D> current_chain(
                segments_with_same_id[i].points.begin(),
                segments_with_same_id[i].points.end());
            merge_status[i] = true;

            bool chain_extended;
            do {
                chain_extended = false;
                for (size_t j = 0; j < segments_with_same_id.size(); ++j) {
                    if (merge_status[j]) continue;
                    auto& other_seg = segments_with_same_id[j];
                    // 尝试拼接到尾部
                    if (distance_square(
                            current_chain.back(), other_seg.points.front()) <
                        STITCHING_TOLERANCE_SQUARED) {
                        current_chain.insert(current_chain.end(),
                            std::next(other_seg.points.begin()),
                            other_seg.points.end());
                        merge_status[j] = true;
                        chain_extended  = true;
                    }
                    // 尝试拼接到头部
                    else if (distance_square(current_chain.front(),
                                 other_seg.points.back()) <
                             STITCHING_TOLERANCE_SQUARED) {
                        current_chain.insert(current_chain.begin(),
                            other_seg.points.begin(),
                            std::prev(other_seg.points.end()));
                        merge_status[j] = true;
                        chain_extended  = true;
                    }
                }
            } while (chain_extended);

            if (current_chain.size() < 4) continue;

            // 一条逻辑车道线拼接完成
            LaneLine new_lane;
            new_lane.temp_id     = temp_id_counter++;
            new_lane.original_id = origin_id;
            new_lane.points.assign(current_chain.begin(), current_chain.end());
            new_lane.props = segments_with_same_id[i].props;  // garren250918
            stitched_lanes.push_back(new_lane);
        }
    }

    LOG(INFO) << "Step 3: Stitched raw segments into " << stitched_lanes.size()
              << " temporary logical lanes.";

    // ======================= 4. 几何去重 =======================
    std::vector<LaneLine> unique_stitched_lanes;
    std::vector<bool>     is_lane_duplicate(stitched_lanes.size(), false);
    for (size_t i = 0; i < stitched_lanes.size(); ++i) {
        if (is_lane_duplicate[i]) continue;
        for (size_t j = i + 1; j < stitched_lanes.size(); ++j) {
            if (is_lane_duplicate[j]) continue;
            if (stitched_lanes[i] == stitched_lanes[j]) {
                is_lane_duplicate[j] = true;
            }
        }
        unique_stitched_lanes.push_back(std::move(stitched_lanes[i]));
    }
    LOG(INFO) << "Step 4: Found " << unique_stitched_lanes.size()
              << " unique lanes after geometric deduplication.";

    return unique_stitched_lanes;
}

void AssignLaneLineIds(std::vector<LaneLine>& lanelines) {
    // ======================= 5. 逻辑车道线识别与重新编号
    // =======================

    // 5.1 对每条线进行多项式拟合，并计算预测点
    for (auto& lane : lanelines) {
        // 多项式拟合
        lane.poly_coeffs = polyfit(lane.points, 3);
        // 计算预测点的y值
        if (!lane.poly_coeffs.empty()) {
            lane.predicted_y_at_far_x =
                polyeval(lane.poly_coeffs, FAR_X_PREDICTION);
        }
    }
    LOG(INFO) << "Step 5.1: calculated far-field y-values.";

    // 5.2 根据远方预测点的y值，分离左右车道
    std::vector<LaneLine*> left_lanes;
    std::vector<LaneLine*> right_lanes;
    for (auto& lane : lanelines) {
        if (lane.predicted_y_at_far_x > 0) {  // 在车辆前进方向，该线位于左侧
            left_lanes.push_back(&lane);
        } else {  // 位于右侧
            right_lanes.push_back(&lane);
        }
    }

    // 5.3 排序并分配新ID
    // 按预测y值的绝对值从小到大排序
    std::sort(
        left_lanes.begin(), left_lanes.end(), [](const auto& a, const auto& b) {
            return a->predicted_y_at_far_x < b->predicted_y_at_far_x;
        });
    std::sort(right_lanes.begin(), right_lanes.end(),
        [](const auto& a, const auto& b) {
            return a->predicted_y_at_far_x > b->predicted_y_at_far_x;
        });

    int other_lane_idx = 10;

    LOG(INFO) << "Step 5.2: Re-indexing lanes based on far-field prediction:";
    for (size_t i = 0; i < left_lanes.size(); ++i) {
        if (left_lanes[i]->props.edge_type != 0) {
            left_lanes[i]->logical_id = 8;
        } else if (i == 0)
            left_lanes[i]->logical_id = 0;  // 左一
        else if (i == 1)
            left_lanes[i]->logical_id = 2;  // 左二
        else
            left_lanes[i]->logical_id = other_lane_idx++;
    }
    for (size_t i = 0; i < right_lanes.size(); ++i) {
        if (right_lanes[i]->props.edge_type != 0) {
            right_lanes[i]->logical_id = 9;
        } else if (i == 0)
            right_lanes[i]->logical_id = 1;  // 右一
        else if (i == 1)
            right_lanes[i]->logical_id = 5;  // 右二
        else
            right_lanes[i]->logical_id = other_lane_idx++;
    }
}

}  // namespace common
}  // namespace hil
