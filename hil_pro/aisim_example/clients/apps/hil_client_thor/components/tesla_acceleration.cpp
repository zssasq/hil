#include <algorithm>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>
#include "components/tesla_acceleration.h"

// ===========================
// 构造函数
// ===========================
TeslaAcceleration::TeslaAcceleration()
    : vehicle_mass(1847.0),
      wheel_radius(0.339),
      gear_ratio(9.0),
      drivetrain_efficiency(0.9),
      drag_coefficient(0.23),
      frontal_area(2.34),
      rolling_resistance_coeff(0.01),
      air_density(1.225),
      g(9.81),
      motor_torque_max(400.0),
      motor_power_max(300e3),
      speed_points(60),
      torque_points(100),
      speed_min(0.1),
      speed_max(60.0),
      torque_min(0.0),
      torque_max_table(400.0)
{
    speed_range.resize(speed_points);
    torque_range.resize(torque_points);
    acceleration_table.resize(speed_points, std::vector<double>(torque_points, 0.0));
}

// ===========================
// 电机扭矩 → 纵向加速度
// ===========================
double TeslaAcceleration::calculate_acceleration(double vehicle_speed, double motor_torque_request)
{
    double motor_angular_velocity = vehicle_speed * gear_ratio / wheel_radius;
    double torque_power_limit = motor_power_max / (motor_angular_velocity + 1e-9);

    double torque_actual = std::min(motor_torque_request, motor_torque_max);
    torque_actual = std::min(torque_actual, torque_power_limit);

    double traction_force = torque_actual * gear_ratio * drivetrain_efficiency / wheel_radius;
    double aerodynamic_force = 0.5 * air_density * drag_coefficient * frontal_area * vehicle_speed * vehicle_speed;
    double rolling_force = vehicle_mass * g * rolling_resistance_coeff;
    double total_resistance = aerodynamic_force + rolling_force;

    return (traction_force - total_resistance) / vehicle_mass;
}

// ===========================
// 构建查表
// ===========================
void TeslaAcceleration::build_table()
{
    for (int i = 0; i < speed_points; ++i)
        speed_range[i] = speed_min + i * (speed_max - speed_min) / (speed_points - 1);

    for (int j = 0; j < torque_points; ++j)
        torque_range[j] = torque_min + j * (torque_max_table - torque_min) / (torque_points - 1);

    for (int i = 0; i < speed_points; ++i)
        for (int j = 0; j < torque_points; ++j)
            acceleration_table[i][j] = calculate_acceleration(speed_range[i], torque_range[j]);
}

// ===========================
// 双线性插值查询
// ===========================
double TeslaAcceleration::query_acceleration(double vehicle_speed, double motor_torque)
{
    int i_low = 0;
    while (i_low < speed_points - 1 && speed_range[i_low + 1] < vehicle_speed) i_low++;
    int j_low = 0;
    while (j_low < torque_points - 1 && torque_range[j_low + 1] < motor_torque) j_low++;

    int i_high = std::min(i_low + 1, speed_points - 1);
    int j_high = std::min(j_low + 1, torque_points - 1);

    double v1 = speed_range[i_low], v2 = speed_range[i_high];
    double T1 = torque_range[j_low], T2 = torque_range[j_high];
    double Q11 = acceleration_table[i_low][j_low];
    double Q12 = acceleration_table[i_low][j_high];
    double Q21 = acceleration_table[i_high][j_low];
    double Q22 = acceleration_table[i_high][j_high];

    if ((v2 - v1) > 1e-6 && (T2 - T1) > 1e-6)
    {
        return 1.0 / ((v2 - v1) * (T2 - T1)) *
               (Q11 * (v2 - vehicle_speed) * (T2 - motor_torque) +
                Q21 * (vehicle_speed - v1) * (T2 - motor_torque) +
                Q12 * (v2 - vehicle_speed) * (motor_torque - T1) +
                Q22 * (vehicle_speed - v1) * (motor_torque - T1));
    }
    else
        return Q11;
}

// ===========================
// 导出查表为 CSV
// ===========================
void TeslaAcceleration::export_table_to_csv(const std::string &filename)
{
    std::ofstream file(filename);
    if (!file.is_open())
    {
        std::cerr << "Failed to open file: " << filename << std::endl;
        return;
    }

    // 表头
    file << "Speed(m/s)";
    for (int j = 0; j < torque_points; ++j)
        file << "," << torque_range[j];
    file << "\n";

    // 表格数据
    for (int i = 0; i < speed_points; ++i)
    {
        file << speed_range[i];
        for (int j = 0; j < torque_points; ++j)
            file << "," << std::setprecision(6) << acceleration_table[i][j];
        file << "\n";
    }

    file.close();
    std::cout << "Acceleration table exported to " << filename << std::endl;
}



size_t TeslaAcceleration::get_total_elements() const {
    return acceleration_table.size() * (acceleration_table.empty() ? 0 : acceleration_table[0].size());
}