#include "driver_model.h"
#include <chrono>
#include <random>

#include <iostream>
#include <vector>
#include <cmath>
#include <limits>

// // for pure persuit
// #include <cmath>
// #include <vector>
// #include <utility>
// #include <limits>
// #include <algorithm>
// // #include "glog/logging.h"

#include <cstdlib>
#include <string>
#include <optional>
#include <filesystem>

namespace hil {
namespace components {

    // ================================
    // read points
    // ================================
    std::vector<std::pair<double, double>> loadLanePointsFromCSV(const std::string& filename) {
        std::vector<std::pair<double, double>> lane_points;

        std::ifstream file(filename);
        if (!file.is_open()) {
            LOG(INFO) << "Failed to open CSV file: " << filename;
            return lane_points;
        }

        std::string line;
        bool is_header = true;

        while (std::getline(file, line)) {
            // 跳过表头 x,y
            if (is_header) {
                is_header = false;
                continue;
            }

            std::stringstream ss(line);
            std::string x_str, y_str;

            if (!std::getline(ss, x_str, ',')) continue;
            if (!std::getline(ss, y_str, ',')) continue;

            double x = std::stod(x_str);
            double y = std::stod(y_str);

            lane_points.emplace_back(x, y);
        }

        return lane_points;
    }

    std::optional<std::string> getEnv(const std::string& key) {
        if (const char* val = std::getenv(key.c_str())) {
            return std::string(val);
        }
        return std::nullopt;
    }

    // ================================
    // Component::OnInit
    // ================================
    bool DriverComponent::OnInit() {
        context_->CreateSubscriber<assvi::VehicleMessage>(
            "/vehicle_sensor/vehicle_sensor",
            [=](std::shared_ptr<assvi::VehicleMessage> msg) {
                vehicle_data_ptr_ = msg;
                // LOG(INFO) << "Vehicle Msg, frame: " << *msg;
            });
        // context_->CreateSubscriber<assfli::FusionLaneMessage>(
        //     "/fusion_lane/fusion_lane_sensor",
        //     [=](std::shared_ptr<assfli::FusionLaneMessage> msg) {
        //         fusionlane_data_ptr_ = msg;
        //         // LOG(INFO) << "FusionLane Msg, frame: " << *msg;
        //     });

        auto scene = getEnv("SCENARIO_XOSC_PATH");
        if (!scene) {
            LOG(ERROR) << "SCENARIO_XOSC_PATH not set";
            return false;   // 或 throw，看你系统设计
        }
        scene_name_  = std::filesystem::path(*scene).stem().string();
        LOG(INFO) << "GET SCENARIO NAME SUCCESSFUL: " << scene_name_;
        std::filesystem::path csv_path = std::filesystem::current_path().parent_path().parent_path().parent_path().parent_path()/ "clients/data/scenarios/AEB_Trajectory_Point" / (scene_name_ + ".csv");
        LOG(INFO) << "SCENARIO path: " << csv_path;
        if (std::filesystem::exists(csv_path)) {
            use_pre_calculated_traj = true;
            lane_points_raw = loadLanePointsFromCSV(csv_path);
        }

        return true;
    }

    // ================================
    // Longitudinal controller
    // ================================
    struct SpeedControlOutput {
        double throttle;   // [0, 1]
        double brake;      // [0, 1]
        double a_cmd;      // 加速度指令 (m/s^2)
    };

    SpeedControlOutput driver_controller_lon(double v_target, double v_current, double dt,
                                            double kp = 0.5, double ki = 0.1, double kd = 0.05,
                                            double a_max = 6.0, double a_min = -6.0) {
        // === PID 内部状态（静态保存） ===
        static double integral = 0.0;
        static double prev_error = 0.0;

        // === 误差 ===
        double error = v_target - v_current;

        // === PID 核心 ===
        integral += error * dt;
        double derivative = (error - prev_error) / dt;
        prev_error = error;

        // === 加速度目标 ===
        double a_cmd = kp * error + ki * integral + kd * derivative;

        // 限幅
        if (a_cmd > a_max) a_cmd = a_max;
        if (a_cmd < a_min) a_cmd = a_min;

        SpeedControlOutput out;

        // === throttle/brake 分离 ===
        if (a_cmd >= 0.0) {
            out.throttle = a_cmd / a_max;
            out.brake = 0.0;
        } else {
            out.throttle = 0.0;
            out.brake = a_cmd / (-a_min);
        }

        // clamp
        out.throttle = std::clamp(out.throttle, 0.0, 1.0);
        out.brake = std::clamp(out.brake, 0.0, 1.0);

        out.a_cmd = a_cmd;

        // LOG(INFO) << "lateral, throttle=" << out.throttle << " brake=" << out.brake << " cmd=" << a_cmd << " v "<< v_target << " v "<< v_current;
        return out;
    }

    // ================================
    // Lateral controller
    // ================================

    double NormalizeAngle(double angle) {
        while (angle > M_PI)  angle -= 2 * M_PI;
        while (angle < -M_PI) angle += 2 * M_PI;
        return angle;
    }

    double Distance(double x1, double y1, double x2, double y2) {
        return std::sqrt((x1 - x2)*(x1 - x2) + (y1 - y2)*(y1 - y2));
    }

    
    double driver_controller_lat(double x, double y, double yaw, double v,
                            double left_distance, double right_distance,
                            const std::vector<std::pair<double, double>>& lane_points, uint64_t count) {
        
        // --- 参数，可根据仿真调节 ---
        double base_k = 1.0;        // Stanley 基本增益
        const double alpha = 0.1;        // 高速稳定因子
        const double max_steer = 1.6;     // 最大方向盘角（弧度）
        const double max_steer_wheel = 540;     // 最大方向盘角
        const double steer_ratio = 14.0;     // 车辆方向盘传动比

        //  动态前视距离（速度相关）
        double lookahead_dist = std::clamp(0.8 + 0.3 * v, 2.0, 8.0); // 前视距离（单位：米）
        // double lookahead_dist = 1.0;

        // === 1. 找最近点（车体系距离）===
        int nearest_idx = 0;
        double min_d = 1e9;
        for (int i = 0; i < lane_points.size(); ++i) {
            double px = lane_points[i].first;
            double py = lane_points[i].second;
            // if (px <= 0) continue;
            double d = std::hypot(px, py);
            if (d < min_d) { min_d = d; nearest_idx = i; }
        }

        // === 2. 找前视点 ===
        int lookahead_id = nearest_idx;
        double dist_sum = 0.0;

        double prev_x = 0.0;
        double prev_y = 0.0;
        for (int i = nearest_idx; i < (int)lane_points.size(); ++i) {
            // LOG(INFO) << "NOW I: " << i;
            double cur_x = lane_points[i].first;
            double cur_y = lane_points[i].second;
            // LOG(INFO) << "NOW cur_x: " << cur_x << " cur_y: " << cur_y;

            if (cur_x > 0.0) {
                double seg = Distance(prev_x, prev_y, cur_x, cur_y);
                dist_sum += seg;
                // LOG(INFO)<<"prev_x "<<prev_x<<" prev_y "<<prev_y<<" cur_x "<<cur_x<<" cur_y "<<cur_y;
                // LOG(INFO) << "CURRENT idx=" << i << " seg=" << seg << " and distance_sum=" << dist_sum;
                prev_x = cur_x;
                prev_y = cur_y;
            }
            lookahead_id = i;

            if (dist_sum >= lookahead_dist) {
                break;
            }
        }
        
        // 保证 lookahead_id 在有效范围内
        if (lookahead_id >= (int)lane_points.size()) lookahead_id = (int)lane_points.size() - 1;

        // === 3. 计算 path_yaw ===
        double dx = lane_points[lookahead_id + 1].first - lane_points[lookahead_id].first;
        double dy = lane_points[lookahead_id + 1].second - lane_points[lookahead_id].second;
        
        double px = lane_points[lookahead_id].first;
        double py = lane_points[lookahead_id].second;
        double path_yaw = atan2(py, px) * 1.1 + atan2(dy, dx);
        // LOG(INFO) << "YAW1=" << atan2(py, px) << "  YAW2=" << atan2(dy, dx);
        // LOG(INFO) << "px=" << lane_points[lookahead_id + 1].first  << "  py=" << lane_points[lookahead_id + 1].second;

        // === 4. 航向误差 ===
        const double K_heading = 2.25;   // 可以在 1.0~2.0 调整
        double heading_error = K_heading * NormalizeAngle(path_yaw);

        // === 5. 横向误差 ===
        // double seg_yaw = atan2(lane_points[nearest_idx+1].second - lane_points[nearest_idx].second,
        //                     lane_points[nearest_idx+1].first - lane_points[nearest_idx].first);
        // double rx = lane_points[nearest_idx].first;
        // double ry = lane_points[nearest_idx].second;
        // double e_y = -sin(seg_yaw) * rx + cos(seg_yaw) * ry;
        double e_y = lane_points[nearest_idx].second;

        double decay_zone = 0.05;  // 在 ±20cm 范围内减弱
        double scale = std::clamp(fabs(e_y) / decay_zone, 0.0, 1.0);
        e_y = e_y * scale;

        // if (count < 50) base_k *= 1.2; // 起步加强
        double k_eff = base_k * (0.01 + alpha * v);

        // // // e_y 大时增益增强，避免软控制
        // double e_factor = 1.0 + 0.8 * std::min(std::abs(e_y), 1.0);
        // k_eff *= e_factor;
        // double l_term = std::max(v, 0.1) / k_eff;
        double l_term = (v + 0.1) / k_eff;

        double cross_term = atan2(e_y * 2.5, l_term);
        
        // === 6. Stanley 控制律 ===
        double steer = (heading_error + cross_term) * 1.5;

        // === 7. 转为方向盘角 ===
        double steer_front_limited = std::clamp(
            steer,
            -max_steer_wheel / steer_ratio,
            +max_steer_wheel / steer_ratio
        );

        // === 8. 最终方向盘限幅 ===
        double steer_wheel = steer_front_limited * steer_ratio;
        steer_wheel = std::clamp(steer_wheel, -max_steer_wheel, +max_steer_wheel);
        

        // === 9. 方向盘变化速率限制（终级防突变）===
        static double last_steer_wheel = 0.0;   // 保持跨周期记忆
        const double max_steer_rate = 300.0;    // 最大方向盘角速度(°/秒) 可调
        const double dt = 0.01;                 // 仿真周期
        const double max_step = max_steer_rate * dt;

        double delta = steer_wheel - last_steer_wheel;
        delta = std::clamp(delta, -max_step, max_step);

        steer_wheel = last_steer_wheel + delta;
        last_steer_wheel = steer_wheel;

        // === LOG ===
        if (count % 10 == 0) {
            LOG(INFO) << "[*] nearest_idx=" << nearest_idx << ",lookahead_id="<<lookahead_id << ",yaw=" << yaw
                        << "    path_yaw=" << path_yaw << ",heading_error=" << heading_error
                        << "    k_eff=" << k_eff << ",e_y=" << e_y << ",l_term=" << l_term << ",cross_term=" << cross_term
                        << "    steer=" << steer
                        << "    steer_front_limited=" << steer_front_limited << ",steer_wheel=" << steer_wheel;
        }

        return steer_wheel;
    }

    double polyeval(const std::vector<double>& coeffs, double x) {  
        // Handle the case of an empty coefficient vector.  
        if (coeffs.empty()) {  
            return 0.0;  
        }  
    
        // Horner's method: start from the highest degree coefficient and work backwards.  
        // The result is accumulated in 'result'.  
        // Example: c_3*x^3 + c_2*x^2 + c_1*x + c_0  =>  ((c_3*x + c_2)*x + c_1)*x + c_0  
        double result = 0.0;  
        for (int i = coeffs.size() - 1; i >= 0; --i) {  
            result = result * x + coeffs[i];  
        }  
        return result;  
    }

    double curvature_est(const std::vector<std::pair<double, double>>& lane_points, int idx)
    {
        auto x1 = lane_points[idx - 10].first;
        auto y1 = lane_points[idx - 10].second;
        auto x2 = lane_points[idx].first;
        auto y2 = lane_points[idx].second;
        auto x3 = lane_points[idx + 10].first;
        auto y3 = lane_points[idx + 10].second;
        // auto [x1, y1] = lane_points[idx - 10]; // 前一个点
        // auto [x2, y2] = lane_points[idx];     // 当前点
        // auto [x3, y3] = lane_points[idx + 10]; // 后一个点

        double dx1 = x2 - x1;
        double dy1 = y2 - y1;
        double dx2 = x3 - x2;
        double dy2 = y3 - y2;

        double det = dx1 * dy2 - dy1 * dx2;  // 叉积 → 符号方向

        double d1 = std::hypot(dx1, dy1);
        double d2 = std::hypot(dx2, dy2);
        double d3 = std::hypot(x3 - x1, y3 - y1);

        double denom = d1 * d2 * d3;
        if (denom < 1e-9) return 0.0;

        double curvature = 2.0 * det / denom;
        // LOG(INFO) << "curvature" << curvature;
        return curvature;   // 带符号：左转>0，右转<0
    }

    // ================================
    // Helper
    // ================================
    int findClosestPointIndex(const std::vector<std::pair<double,double>>& points,
                            double car_x, double car_y)
    {
        double min_dist = std::numeric_limits<double>::max();
        int min_idx = 0;

        for (int i = 0; i < points.size(); ++i) {
            double dx = points[i].first - car_x;
            double dy = points[i].second - car_y;
            double dist = dx * dx + dy * dy;
            if (dist < min_dist) {
                min_dist = dist;
                min_idx = i;
            }
        }
        return min_idx;
    }

    // 提取局部航迹并转换到自车坐标系
    void extractLocalLanePoints(const std::vector<std::pair<double,double>>& lane_points_raw,
                                std::vector<std::pair<double,double>>& lane_points,
                                double car_x, double car_y,
                                double car_yaw) {
        lane_points.clear();

        if (lane_points_raw.empty()) return;
        LOG(INFO) << "car_x " << car_x << " car_y " << car_y << " car_yaw " << car_yaw;

        // 1. 最近点
        int closest_idx = findClosestPointIndex(lane_points_raw, car_x, car_y);
        // LOG(INFO) << "closest_idx " << closest_idx;

        int back_n  = 20;   // 后向点数
        int front_n = 60;   // 前向点数

        int start_idx = std::max(0, closest_idx - back_n);
        int end_idx   = std::min((int)lane_points_raw.size() - 1, closest_idx + front_n);

        // 2. 旋转矩阵预计算
        double cos_yaw = std::cos(car_yaw);
        double sin_yaw = std::sin(car_yaw);

        // 3. 保存并转换到自车坐标系
        for (int i = start_idx; i <= end_idx; ++i) {
            double dx = lane_points_raw[i].first  - car_x;
            double dy = lane_points_raw[i].second - car_y;

            // 全局 -> 车体坐标
            double local_x =  dx * cos_yaw + dy * sin_yaw;
            double local_y = -dx * sin_yaw + dy * cos_yaw;
            lane_points.emplace_back(local_x, local_y);
            // LOG(INFO) << "ori_x=" <<lane_points_raw[i].first <<" ori_y=" <<lane_points_raw[i].second << " local_x="<<local_x << " local_y="<< local_y;
        }
    }

    // ================================
    // Component::OnTick
    // ================================
    bool DriverComponent::OnTick(uint64_t nano_ts) {
        if (!vehicle_data_ptr_ ) {
            LOG(INFO) << "Waiting for vehicle_data_ptr_...";

            if (!vehicle_data_ptr_) {
                LOG(INFO) << "waiting for vehicle data ptr";
            }
            return false;
        }

        // === get vehicle data ===
        const auto& rt_transform_data = vehicle_data_ptr_->m_vehicle_transform.m_body_transform;
        glm::mat4 rt_transform = glm::make_mat4(rt_transform_data.data());
        // double sim_x = rt_transform[3][0];
        // LOG(INFO) << "get sim_x: " << sim_x << " + " << vehicle_data_ptr_->m_vehicle_transform.m_body_transform[12];
        // double sim_y = rt_transform[3][1];
        // LOG(INFO) << "get sim_y: " << sim_y << " + " << vehicle_data_ptr_->m_vehicle_transform.m_body_transform[13];

        // double yaw = std::atan2(rt_transform[1][0], rt_transform[0][0]);
        // double yaw1 = std::atan2(rt_transform[0][0], rt_transform[0][1]); // X轴: 东/北
        double yaw = std::atan2(rt_transform[0][1], rt_transform[0][0]); // X轴: 北/东
        // double yaw3 = std::atan2(rt_transform[1][0], rt_transform[1][1]); // Y轴: 东/北
        
        const auto& speed = vehicle_data_ptr_->m_vehicle_state.m_vehicle_speed_mps;

        // =============================================
        // 生成自车车道中心线点 (基于多项式拟合结果)
        // =============================================
        auto lane_info = control_state_->GetLaneInfo();
        auto left_distance = lane_info.left_distance;
        auto right_distance = lane_info.right_distance;
        // LOG(INFO) << "get left_distance: " << left_distance;
        // LOG(INFO) << "get right_distance: " << right_distance;

        auto left_lane_polys = lane_info.left_poly_coeffs;
        auto right_lane_polys = lane_info.right_poly_coeffs;
        if (left_lane_polys.empty() || right_lane_polys.empty()) {
            LOG(INFO) << "no perception lane info, SKIP";
            return true;
        }
        
        std::vector<std::pair<double, double>> lane_points;

        double sim_x = rt_transform[3][0];
        double sim_y = rt_transform[3][1];

        const double X_MAX = 10.0;      // 向前生成 30 米
        const double X_STEP = 0.1;      // 每 0.5 米一个点
        const double X_ORI = -2.0;      // 起始x坐标

        static double curv = 0.0;

        if (use_pre_calculated_traj) {
            extractLocalLanePoints(lane_points_raw, lane_points, sim_x, sim_y, yaw);
        } 
        else {
            if (left_lane_polys.size() == right_lane_polys.size() && !left_lane_polys.empty()) {
                for (double x = X_ORI; x <= X_MAX; x += X_STEP) {
                    double y_left  = polyeval(left_lane_polys,  x);
                    double y_right = polyeval(right_lane_polys, x);

                    double y_center = (y_left + y_right) / 2.0;
                    double offset = 0.0;
                    if (std::abs(curv) > 0.001) {offset = curv * 100;}
                    lane_points.emplace_back(x, y_center+offset);
                    // lane_points.emplace_back(x, y_center-0.5);
                }
            } 
            else {
                LOG(WARNING) << "Lane polynomial data unavailable or mismatched! Using fallback empty lane_points.";
            }
        }

        // === Driver Controller ===
        control_state_->SetSpd(speed);

        curv = curvature_est(lane_points, (4.0-X_ORI)/X_STEP);
        control_state_->SetCurvature(curv);

        double driver_cmd_lat = driver_controller_lat(0, 0, yaw, speed, left_distance, right_distance, lane_points, count_);
        control_state_->SetDriverSteering(driver_cmd_lat);

        if (control_state_->GetCruiseSpd() >= 0) {
            auto driver_cmd_lon = driver_controller_lon(control_state_->GetCruiseSpd(), speed, 0.05);
            control_state_->SetDriverThrottle(driver_cmd_lon.throttle, 0.0);
            control_state_->SetDriverBrake(driver_cmd_lon.brake, 0.0);
        }
        // LOG(INFO) << "pass cmd " << driver_cmd_lon.throttle << " " << driver_cmd_lon.brake;


        count_++;
        return true;
    }
}  // namespace components
}  // namespace hil