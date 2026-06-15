#ifndef TESLA_ACCELERATION_H
#define TESLA_ACCELERATION_H

#include <vector>
#include <string>

class TeslaAcceleration
{
public:
    // 构造函数
    TeslaAcceleration();

    // 电机扭矩 → 纵向加速度
    double calculate_acceleration(double vehicle_speed, double motor_torque_request);

    // 构建查表
    void build_table();

    // 双线性插值查询
    double query_acceleration(double vehicle_speed, double motor_torque);

    // 导出查表为 CSV
    void export_table_to_csv(const std::string &filename);

    size_t get_total_elements() const;

private:
    // ===========================
    // Tesla Model 3 Performance 参数
    // ===========================
    const double vehicle_mass;
    const double wheel_radius;
    const double gear_ratio;
    const double drivetrain_efficiency;
    const double drag_coefficient;
    const double frontal_area;
    const double rolling_resistance_coeff;
    const double air_density;
    const double g;

    // 电机参数
    const double motor_torque_max;
    const double motor_power_max;

    // 查表参数
    const int speed_points;
    const int torque_points;
    const double speed_min;
    const double speed_max;
    const double torque_min;
    const double torque_max_table;

    // 查表数据
    std::vector<double> speed_range;
    std::vector<double> torque_range;
    std::vector<std::vector<double> > acceleration_table;
};

#endif
