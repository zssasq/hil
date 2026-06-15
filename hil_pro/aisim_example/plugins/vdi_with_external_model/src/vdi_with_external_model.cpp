/*
Copyright 2024, AIMOTIVE

This software is aiMotive Kft ("AIMOTIVE") copyrighted materials, and your use is governed by the
express license under which they were provided to you ("License"), either under End User License Agreement,
or Software License Agreement for the use of aiSim as the case may be.
*/

#include "example/vdi_with_external_model/vdi_with_external_model.h"
#include <aimotive/vehicle_dynamics/vehicle_factory.h>

namespace aim::sim::example::vehicle_dynamics {

// FMU value references
#define VR_BRAKE_PEDAL 0
#define VR_GAS_PEDAL 1
#define VR_STEERING_ANGLE 2

#define VR_CHASSIS_INITIAL_POSITION_X 27
#define VR_CHASSIS_INITIAL_POSITION_Y 28
#define VR_CHASSIS_INITIAL_POSITION_Z 29
#define VR_CHASSIS_INITIAL_YAW_ANGLE 30
#define VR_CHASSIS_INITIAL_PITCH_ANGLE 31
#define VR_CHASSIS_INITIAL_ROLL_ANGLE 32
#define VR_CHASSIS_INITIAL_SPEED 33

#define VR_RT_WHEEL_FRONT_LEFT_POS_X 34
#define VR_RT_WHEEL_FRONT_LEFT_POS_Y 35
#define VR_RT_WHEEL_FRONT_LEFT_POS_Z 36
#define VR_RT_WHEEL_FRONT_LEFT_NORM_X 37 
#define VR_RT_WHEEL_FRONT_LEFT_NORM_Y 38
#define VR_RT_WHEEL_FRONT_LEFT_NORM_Z 39

#define VR_RT_WHEEL_REAR_LEFT_POS_X 46
#define VR_RT_WHEEL_REAR_LEFT_POS_Y 47
#define VR_RT_WHEEL_REAR_LEFT_POS_Z 48
#define VR_RT_WHEEL_REAR_LEFT_NORM_X 49
#define VR_RT_WHEEL_REAR_LEFT_NORM_Y 50
#define VR_RT_WHEEL_REAR_LEFT_NORM_Z 51

// UDP signals
#define DO_STEP_SIGNAL 100
#define STEP_FINISHED_SIGNAL 101
#define FMU_DATA_SIGNAL 102
#define SIMULATION_TIME_SIGNAL 103
#define RESET_FMU_SIGNAL 104


extern "C" {
aim::sim::vehicle_dynamics::VehicleDynamicsFactory Createvdi_with_external_model = []([[maybe_unused]] utils::toolchain_tools::ToolchainHandler& /*handler*/, //TODO
                                                           const MultiValueObject& /*parameters*/,
                                                           const std::string& /*name*/,
                                                           const aim::sim::vehicle_dynamics::KinematicState& kinematic_state) {
        return std::unique_ptr<aim::sim::vehicle_dynamics::IVehicleDynamics>{ new VDIWithExternalModel(kinematic_state) };
    };
}

inline vehicle_dynamics::Chassis::Chassis()
    : m_yaw_angle_derivator(aim::sim::vehicle_dynamics::CreateSignalDerivator())
    , m_pitch_angle_derivator(aim::sim::vehicle_dynamics::CreateSignalDerivator())
    , m_roll_angle_derivator(aim::sim::vehicle_dynamics::CreateSignalDerivator())
    , m_x_pos_derivator(aim::sim::vehicle_dynamics::CreateSignalDerivator())
    , m_y_pos_derivator(aim::sim::vehicle_dynamics::CreateSignalDerivator())
    , m_z_pos_derivator(aim::sim::vehicle_dynamics::CreateSignalDerivator())
{
}

inline void vehicle_dynamics::Chassis::SetData(const ChassisData& chassis_data, double time_step)
{
    std::lock_guard<std::mutex> lock(m_mutex);

    m_speed = chassis_data.speed;
    //Orientation:
    {
        m_pom = geometry_tools::EulerZYXToMatrix(chassis_data.orientation.x, chassis_data.orientation.y, chassis_data.orientation.z);
        m_yaw_angle_derivator->AddData(time_step, chassis_data.orientation.x);
        m_pitch_angle_derivator->AddData(time_step, chassis_data.orientation.y);
        m_roll_angle_derivator->AddData(time_step, chassis_data.orientation.z);
    }

    //Angular velocity local->global:
    {
        m_angular_velocity_local.x = m_yaw_angle_derivator->GetFirstDerivative();
        m_angular_velocity_local.y = m_pitch_angle_derivator->GetFirstDerivative();
        m_angular_velocity_local.z = m_roll_angle_derivator->GetFirstDerivative();
        m_angular_velocity_global = m_pom * glm::dvec4{ m_angular_velocity_local, 0.0 };
    }

    //Position:
    {
        aim::sim::numerical_utils::copy_xyz(chassis_data.position, m_pom[3]);
        m_x_pos_derivator->AddData(time_step, chassis_data.position.x);
        m_y_pos_derivator->AddData(time_step, chassis_data.position.y);
        m_z_pos_derivator->AddData(time_step, chassis_data.position.z);
    }

    //Linear velocity global->local
    {
        m_linear_velocity_global.x = m_x_pos_derivator->GetFirstDerivative();
        m_linear_velocity_global.y = m_y_pos_derivator->GetFirstDerivative();
        m_linear_velocity_global.z = m_z_pos_derivator->GetFirstDerivative();
        const glm::dmat3 inv_pom = glm::inverse(m_pom);
        m_linear_velocity_local = inv_pom * m_linear_velocity_global;
    }

    //Local acc x,y directly
    {
        m_linear_acceleration_local.y = chassis_data.lat_acceleration;
        m_linear_acceleration_local.x = chassis_data.long_acceleration;
    }

    //Global acc based on derivation for local z
    {
        m_linear_acceleration_global.x = m_x_pos_derivator->GetSecondDerivative();
        m_linear_acceleration_global.y = m_y_pos_derivator->GetSecondDerivative();
        m_linear_acceleration_global.z = m_z_pos_derivator->GetSecondDerivative();

        const glm::dvec3 up = m_pom[2];
        m_linear_acceleration_local.z = glm::dot(up, m_linear_acceleration_global);
    }

    //Acc local->global:
    {
        m_linear_acceleration_global = m_pom * glm::dvec4{ m_linear_acceleration_local, 0.0 };
    }
}

inline const glm::dmat4& vehicle_dynamics::Chassis::GetPom() const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    return m_pom;
}

inline const glm::dmat4& vehicle_dynamics::Chassis::GetPomCOG() const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    return m_pom;
}

inline double vehicle_dynamics::Chassis::GetSignedSpeed() const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    return m_speed;
}

inline aim::sim::vehicle_dynamics::SectionType vehicle_dynamics::Chassis::GetSectionType() const
{
    return aim::sim::vehicle_dynamics::SectionType::Driven;
}

inline void vehicle_dynamics::Chassis::UpdateFromDynamicState(const aim::sim::vehicle_dynamics::DynamicState& dyn_state)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    m_linear_velocity_global = dyn_state.m_linear_velocity_global;
    m_angular_velocity_global = dyn_state.m_angular_velocity_global;
    m_linear_acceleration_global = dyn_state.m_linear_acceleration_global;

    m_linear_velocity_local = dyn_state.m_linear_velocity_local;
    m_angular_velocity_local = dyn_state.m_angular_velocity_local;
    m_linear_acceleration_local = dyn_state.m_linear_acceleration_local;
}

inline const glm::dvec3& vehicle_dynamics::Chassis::GetLinearVelocityGlobal() const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    return m_linear_velocity_global;
}

inline const glm::dvec3& vehicle_dynamics::Chassis::GetLinearVelocityLocal() const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    return m_linear_velocity_local;
}

inline const glm::dvec3& vehicle_dynamics::Chassis::GetAngularVelocityGlobal() const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    return m_angular_velocity_global;
}

inline const glm::dvec3& vehicle_dynamics::Chassis::GetAngularVelocityLocal() const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    return m_angular_velocity_local;
}

inline const glm::dvec3& vehicle_dynamics::Chassis::GetLinearAccelerationGlobal() const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    return m_linear_acceleration_global;
}

inline const glm::dvec3& vehicle_dynamics::Chassis::GetLinearAccelerationLocal() const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    return m_linear_acceleration_local;
}

inline vehicle_dynamics::Wheel::Wheel(const Wheel& other)
    : m_pom(other.m_pom)
    , m_linear_velocity_global(other.m_linear_velocity_global)
    , m_angular_speed(other.m_angular_speed)
    , m_angular_position(other.m_angular_position)
    , m_index(other.m_index)
    , m_properties(other.m_properties)
{
}

inline void vehicle_dynamics::Wheel::SetData(double angular_speed, const glm::dmat4& pom, double angular_position, glm::dvec3 linear_velocity_global)
{
    std::lock_guard<std::mutex> lock(m_mutex);

    m_angular_speed = angular_speed;
    m_pom = pom;
    m_angular_position = angular_position;
    aim::sim::numerical_utils::rotate_pom_around_direction(m_pom, m_angular_position, 1);
    m_linear_velocity_global = linear_velocity_global;
}

inline void vehicle_dynamics::Wheel::InitProperties(const size_t index)
{
    m_index = index;
    m_properties.m_type = aim::sim::vehicle_dynamics::RotatingPartProperties::Type::Wheel;
    m_properties.m_axle_position = (index < 2) ? aim::sim::vehicle_dynamics::RotatingPartProperties::AxlePosition::Front
                                               : aim::sim::vehicle_dynamics::RotatingPartProperties::AxlePosition::Rear;
    m_properties.m_side =
        ((index % 2) == 0) ? aim::sim::vehicle_dynamics::RotatingPartProperties::Side::Left : aim::sim::vehicle_dynamics::RotatingPartProperties::Side::Right;
    m_properties.m_axle_index = static_cast<uint32_t>(index / 2);
}

inline size_t vehicle_dynamics::Wheel::GetIndex() const
{
    return m_index;
}

inline const aim::sim::vehicle_dynamics::RotatingPartProperties& vehicle_dynamics::Wheel::GetProperties() const
{
    return m_properties;
}

inline const glm::dmat4& vehicle_dynamics::Wheel::GetPom() const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    return m_pom;
}

inline const glm::dvec3& vehicle_dynamics::Wheel::GetLinearVelocityGlobal() const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    return m_linear_velocity_global;
}

inline double vehicle_dynamics::Wheel::GetAngularPosition() const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    return m_angular_position;
}

inline double vehicle_dynamics::Wheel::GetAngularSpeed() const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    return m_angular_speed;
}

VDIWithExternalModel::VDIWithExternalModel(const aim::sim::vehicle_dynamics::KinematicState& kinematic_state)
    : m_socket_manager([](auto) {})
    , m_initial_state(kinematic_state)
    , m_communication_initialized(false)
{
    Wheel fl_wheel;
    fl_wheel.InitProperties(0);
    m_wheels.push_back(fl_wheel);

    Wheel fr_wheel;
    fr_wheel.InitProperties(1);
    m_wheels.push_back(fr_wheel);

    Wheel bl_wheel;
    bl_wheel.InitProperties(2);
    m_wheels.push_back(bl_wheel);

    Wheel br_wheel;
    br_wheel.InitProperties(3);
    m_wheels.push_back(br_wheel);
}

inline vehicle_dynamics::VDIWithExternalModel::~VDIWithExternalModel()
{
    m_socket_manager.Stop();
}

inline void vehicle_dynamics::VDIWithExternalModel::SendData(uint32_t id, double value)
{
    if (!m_communication_initialized)
        return;

    auto buffer_size = sizeof(double) + sizeof(uint32_t);
    DoubleEndBuffer buffer(buffer_size, 0);
    buffer.push_back(id);
    buffer.push_back(value);
    m_udp_socket->AsyncSendPacketTo(std::move(buffer), network::TcpUdpEndpoint("127.0.0.1:8895"));
}

inline void vehicle_dynamics::VDIWithExternalModel::HandleIncomingData(std::shared_ptr<network::UdpSocket> socket)
{
    auto read_data = socket->ReadPacketFrom();
    auto& [buffer, ep] = read_data;
    uint32_t signal_type = buffer.pop_front<uint32_t>();
    if (signal_type == STEP_FINISHED_SIGNAL)  //Step finished
        m_wait_for_step_finished.clear();
    if (signal_type == FMU_DATA_SIGNAL)
    {
        auto incoming_data = buffer.pop_front<FMUData>();
        chassis.SetData(incoming_data.chassis_data, m_time_step.load());
        ProcessWheelData(incoming_data.wheel_data);
    }
    if (signal_type == SIMULATION_TIME_SIGNAL)
    {
        m_simulated_time = buffer.pop_front<double>();
    }
}

inline void vehicle_dynamics::VDIWithExternalModel::SendInputs()
{
    // Longitudinal command
    const double brake_pedal = std::min(m_longitudinal_command, 0.0);
    SendData(VR_BRAKE_PEDAL, brake_pedal);

    const double acc_pedal = std::max(m_longitudinal_command, 0.0);
    SendData(VR_GAS_PEDAL, acc_pedal);

    //Lateral command
    SendData(VR_STEERING_ANGLE, m_lateral_command);
}

inline void vehicle_dynamics::VDIWithExternalModel::ProcessWheelData(const WheelData& wheel_data)
{
    auto temp_pom = chassis.GetPom();
    aim::sim::numerical_utils::copy_xyz(wheel_data.fl_position, temp_pom[3]);
    m_wheels[0].SetData(wheel_data.rotation_speed, temp_pom, wheel_data.angular_position, chassis.GetLinearVelocityGlobal());

    temp_pom = chassis.GetPom();
    aim::sim::numerical_utils::copy_xyz(wheel_data.fr_position, temp_pom[3]);
    m_wheels[1].SetData(wheel_data.rotation_speed, temp_pom, wheel_data.angular_position, chassis.GetLinearVelocityGlobal());

    temp_pom = chassis.GetPom();
    aim::sim::numerical_utils::copy_xyz(wheel_data.bl_position, temp_pom[3]);
    m_wheels[2].SetData(wheel_data.rotation_speed, temp_pom, wheel_data.angular_position, chassis.GetLinearVelocityGlobal());

    temp_pom = chassis.GetPom();
    aim::sim::numerical_utils::copy_xyz(wheel_data.br_position, temp_pom[3]);
    m_wheels[3].SetData(wheel_data.rotation_speed, temp_pom, wheel_data.angular_position, chassis.GetLinearVelocityGlobal());
}

inline double vehicle_dynamics::VDIWithExternalModel::GetActualLongitudinalCommand() const
{
    return m_longitudinal_command;
}

inline aim::sim::vehicle_dynamics::LongitudinalCommandType vehicle_dynamics::VDIWithExternalModel::GetLongitudinalCommandType() const
{
    return aim::sim::vehicle_dynamics::LongitudinalCommandType::Invalid;
}

inline aim::sim::vehicle_dynamics::VehicleGear vehicle_dynamics::VDIWithExternalModel::GetGearPosition() const
{
    return m_gear;
}

inline double vehicle_dynamics::VDIWithExternalModel::GetActualSteeringWheelAngle() const
{
    return m_lateral_command;
}

inline void vehicle_dynamics::VDIWithExternalModel::SetLongitudinalCommand(const double command)
{
    m_longitudinal_command = command;
}

inline void vehicle_dynamics::VDIWithExternalModel::SetGearPosition(const aim::sim::vehicle_dynamics::VehicleGear gear)
{
    m_gear = gear;
}

inline void vehicle_dynamics::VDIWithExternalModel::SetLateralCommand(const double angle)
{
    m_lateral_command = angle;
}

inline void vehicle_dynamics::VDIWithExternalModel::Initialize()
{
    m_socket_manager.Start();
    m_udp_socket = m_socket_manager.CreateUdpSocket(
        "external_vehicle_dynaimcs", network::TcpUdpEndpoint("127.0.0.1:8899"), [this](auto socket) { this->HandleIncomingData(socket); }, [](auto, auto) {});
}

inline void vehicle_dynamics::VDIWithExternalModel::SendInitialData()
{
    SendData(RESET_FMU_SIGNAL, 0);  // Reset the FMU
    SendData(VR_CHASSIS_INITIAL_POSITION_X, m_initial_state.m_first_section_pom_global[3].x);
    SendData(VR_CHASSIS_INITIAL_POSITION_Y, m_initial_state.m_first_section_pom_global[3].y);
    SendData(VR_CHASSIS_INITIAL_POSITION_Z, m_initial_state.m_first_section_pom_global[3].z);
    SendData(VR_CHASSIS_INITIAL_SPEED, m_initial_state.m_speed);
    double yaw = 0.0;
    double pitch = 0.0;
    double roll = 0.0;
    geometry_tools::ExtractEulerZYX(m_initial_state.m_first_section_pom_global, yaw, pitch, roll);
    SendData(VR_CHASSIS_INITIAL_YAW_ANGLE, yaw);
    SendData(VR_CHASSIS_INITIAL_PITCH_ANGLE, pitch);
    SendData(VR_CHASSIS_INITIAL_ROLL_ANGLE, roll);
}

inline void vehicle_dynamics::VDIWithExternalModel::DoStep(const double time_step)
{
    if (!m_communication_initialized)
    {
        Initialize();
        m_communication_initialized = true;
        SendInitialData();
    }
    m_time_step.store(time_step);
    SendInputs();
    m_wait_for_step_finished.test_and_set();
    SendData(DO_STEP_SIGNAL, time_step);

    //wait for FMU step finish
    while (m_wait_for_step_finished.test_and_set())
    {
    }
}

inline double vehicle_dynamics::VDIWithExternalModel::GetTimeStepLimit() const
{
    return 0.05;
}

inline double vehicle_dynamics::VDIWithExternalModel::GetSimulatedTime() const
{
    return m_simulated_time;
}

inline double vehicle_dynamics::VDIWithExternalModel::GetSignedSpeed() const
{
    return chassis.GetSignedSpeed();
}

inline const std::vector<aim::sim::vehicle_dynamics::RoadPointsInput>& vehicle_dynamics::VDIWithExternalModel::GetContactPoints()
{
    m_contact_points.resize(m_wheels.size());
    const glm::dvec3 up = GetSection(0).GetPom()[2];
    for (size_t i = 0; i < m_wheels.size(); ++i)
    {
        auto& contact_point = m_contact_points[i];
        auto& wheel = m_wheels[i];
        contact_point.m_estimated_position = wheel.GetPom()[3];
        contact_point.m_spring_direction = up;
        contact_point.m_speed = wheel.GetLinearVelocityGlobal();
        contact_point.m_estimated_position -= m_nominal_level_of_reference_point * contact_point.m_spring_direction;
    }
    return m_contact_points;
}

inline void vehicle_dynamics::VDIWithExternalModel::SetRoadPoints(const std::vector<aim::sim::vehicle_dynamics::RoadPointAndId>& road_points)
{
    // Send front left road point data
    SendData(VR_RT_WHEEL_FRONT_LEFT_POS_X, road_points[0].m_road_point.m_hit_point.x);
    SendData(VR_RT_WHEEL_FRONT_LEFT_POS_Y, road_points[0].m_road_point.m_hit_point.y);
    SendData(VR_RT_WHEEL_FRONT_LEFT_POS_Z, road_points[0].m_road_point.m_hit_point.z);
    SendData(VR_RT_WHEEL_FRONT_LEFT_NORM_X, road_points[0].m_road_point.m_hit_normal.x);
    SendData(VR_RT_WHEEL_FRONT_LEFT_NORM_Y, road_points[0].m_road_point.m_hit_normal.y);
    SendData(VR_RT_WHEEL_FRONT_LEFT_NORM_Z, road_points[0].m_road_point.m_hit_normal.z);

    // Send back left road point data
    SendData(VR_RT_WHEEL_REAR_LEFT_POS_X, road_points[2].m_road_point.m_hit_point.x);
    SendData(VR_RT_WHEEL_REAR_LEFT_POS_Y, road_points[2].m_road_point.m_hit_point.y);
    SendData(VR_RT_WHEEL_REAR_LEFT_POS_Z, road_points[2].m_road_point.m_hit_point.z);
    SendData(VR_RT_WHEEL_REAR_LEFT_NORM_X, road_points[2].m_road_point.m_hit_normal.x);
    SendData(VR_RT_WHEEL_REAR_LEFT_NORM_Y, road_points[2].m_road_point.m_hit_normal.y);
    SendData(VR_RT_WHEEL_REAR_LEFT_NORM_Z, road_points[2].m_road_point.m_hit_normal.z);
}

inline uint32_t vehicle_dynamics::VDIWithExternalModel::GetNumberOfSections() const
{
    return 1;
}

inline const aim::sim::vehicle_dynamics::ISection& vehicle_dynamics::VDIWithExternalModel::GetSection(const uint32_t) const
{
    return chassis;
}

inline uint32_t vehicle_dynamics::VDIWithExternalModel::GetNumberOfBearingedParts(const uint32_t) const
{
    return static_cast<uint32_t>(m_wheels.size());
}

inline const aim::sim::vehicle_dynamics::IRotatingPart& vehicle_dynamics::VDIWithExternalModel::GetBearingedPart(
    const uint32_t bearinged_part_id,
    const uint32_t) const
{
    return m_wheels[bearinged_part_id];
}

inline const glm::dmat4x4& vehicle_dynamics::VDIWithExternalModel::GetStablePom(const uint32_t) const
{
    return chassis.GetPom();
}

inline double vehicle_dynamics::VDIWithExternalModel::GetNominalLevelOfReferencePoint() const
{
    return m_nominal_level_of_reference_point;
}

}
