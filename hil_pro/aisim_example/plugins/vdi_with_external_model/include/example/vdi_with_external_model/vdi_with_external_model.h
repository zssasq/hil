/*
Copyright 2024, AIMOTIVE

This software is aiMotive Kft ("AIMOTIVE") copyrighted materials, and your use is governed by the
express license under which they were provided to you ("License"), either under End User License Agreement,
or Software License Agreement for the use of aiSim as the case may be.
*/
#include <atomic>

#include <aimotive/vehicle_dynamics/i_vehicle_dynamics.h>
#include <aimotive/vehicle_dynamics/rotating_part.h>
#include <aimotive/vehicle_dynamics/section_base.h>
#include <aimotive/simulator/network/interface/socket_manager.h>
#include <aimotive/vehicle_dynamics/kinematic_state.h>
#include <aimotive/simengine/common/geometry_tools.h>
#include <aimotive/utils/numerical_utils/common_helper_templates.h>
#include <aimotive/simulator/utils/api_types/interface/primitive_compound_types.h>
#include <aimotive/simulator/utils/api_types/interface/primitive_compound_type_serializers.h>
#include "aimotive/numerical_tools/i_signal_derivator.h"
#include <aimotive/numerical_tools/signal_derivator_factory.h>
#include <aimotive/utils/numerical_utils/geometry_helper_templates.h>


#pragma once


namespace aim::sim::example::vehicle_dynamics {


struct ChassisData
{
    double speed{0};
    double long_acceleration{ 0 };
    double lat_acceleration{ 0 };
    api::double3 orientation;
    api::double3 position;
};
AIM_SIM_GENERATE_SERIALIZER(ChassisData, speed, long_acceleration, lat_acceleration, orientation, position)


struct WheelData
{
    double rotation_speed;
    double angular_position;
    api::double3 fl_position;
    api::double3 fr_position;
    api::double3 bl_position;
    api::double3 br_position;
};
AIM_SIM_GENERATE_SERIALIZER(WheelData, rotation_speed, angular_position, fl_position, fr_position, bl_position, br_position)

struct FMUData
{
    ChassisData chassis_data;
    WheelData wheel_data;
};
AIM_SIM_GENERATE_SERIALIZER(FMUData, FMUData::chassis_data, FMUData::wheel_data)


class Chassis : public aim::sim::vehicle_dynamics::SectionBase
{
public:
    Chassis();

    void SetData(const ChassisData& chassis_data, double time_step);

    const glm::dmat4& GetPom() const override;
    const glm::dmat4& GetPomCOG() const override;
    double GetSignedSpeed() const override;
    aim::sim::vehicle_dynamics::SectionType GetSectionType() const override;
    void UpdateFromDynamicState(const aim::sim::vehicle_dynamics::DynamicState& dyn_state) override;
    const glm::dvec3& GetLinearVelocityGlobal() const override;
    const glm::dvec3& GetLinearVelocityLocal() const override;
    const glm::dvec3& GetAngularVelocityGlobal() const override;
    const glm::dvec3& GetAngularVelocityLocal() const override;
    const glm::dvec3& GetLinearAccelerationGlobal() const override;
    const glm::dvec3& GetLinearAccelerationLocal() const override;

private:
    mutable std::mutex m_mutex;
    glm::dmat4 m_pom{ 1.0 };
    double m_speed{ 0 };

    //Derivators for missing fmu outputs:
    std::unique_ptr<aim::sim::vehicle_dynamics::ISignalDerivator> m_yaw_angle_derivator;
    std::unique_ptr<aim::sim::vehicle_dynamics::ISignalDerivator> m_pitch_angle_derivator;
    std::unique_ptr<aim::sim::vehicle_dynamics::ISignalDerivator> m_roll_angle_derivator;
    std::unique_ptr<aim::sim::vehicle_dynamics::ISignalDerivator> m_x_pos_derivator;
    std::unique_ptr<aim::sim::vehicle_dynamics::ISignalDerivator> m_y_pos_derivator;
    std::unique_ptr<aim::sim::vehicle_dynamics::ISignalDerivator> m_z_pos_derivator;
};

class Wheel : public aim::sim::vehicle_dynamics::IRotatingPart
{
public:
    Wheel()
    {
    }

    Wheel(const Wheel& other);

    void SetData(double angular_speed, const glm::dmat4& pom, double angular_position, glm::dvec3 linear_velocity_global);
    void InitProperties(const size_t index);
    size_t GetIndex() const override;
    const aim::sim::vehicle_dynamics::RotatingPartProperties& GetProperties() const override;
    const glm::dmat4& GetPom() const override;
    const glm::dvec3& GetLinearVelocityGlobal() const override;
    double GetAngularPosition() const override;
    double GetAngularSpeed() const override;

private:
    mutable std::mutex m_mutex;
    glm::dmat4x4 m_pom{ 1.0 };
    glm::dvec3 m_linear_velocity_global{ 0.0 };
    double m_angular_speed = 0.0;
    double m_angular_position = 0.0;

    size_t m_index = 0;
    aim::sim::vehicle_dynamics::RotatingPartProperties m_properties;
};

class VDIWithExternalModel : public aim::sim::vehicle_dynamics::IVehicleDynamics
{
public:
    VDIWithExternalModel(const aim::sim::vehicle_dynamics::KinematicState& kinematic_state);

    ~VDIWithExternalModel();

    void SendData(uint32_t id, double value);
    void HandleIncomingData(std::shared_ptr<network::UdpSocket> socket);

    void SendInputs();

    void ProcessWheelData(const WheelData& wheel_data);

    double GetActualLongitudinalCommand() const override;

    aim::sim::vehicle_dynamics::LongitudinalCommandType GetLongitudinalCommandType() const override;

    aim::sim::vehicle_dynamics::VehicleGear GetGearPosition() const override;

    double GetActualSteeringWheelAngle() const override;

    double GetActualSteeringWheelAngleRate() const override
    {
        return 0.0; // Not implemented
    }

    bool GetParkingBrake() const override
    {
        return false; // Not implemented
    }

    double EstimateActualCurvature() const override
    {
        return 0.0;  //Not implemented
    }

    void SetLongitudinalCommand(const double command) override;

    void SetParkingBrake(const bool /*active*/) override
    {
        // Empty implementation
    }

    void SetGearPosition(const aim::sim::vehicle_dynamics::VehicleGear gear) override;

    void SetLateralCommand(const double angle) override;

    void AddExternalForce(const glm::dvec3& /*force*/, const uint32_t /*section_id*/) override
    {
        // Empty implementation
    }

    void AddExternalTorque(const glm::dvec3& /*torque*/, const uint32_t /*section_id*/) override
    {
        // Empty implementation
    }

    void Initialize();

    void SendInitialData();

    void DoStep(const double time_step) override;

    void SetDynamicState(const aim::sim::vehicle_dynamics::DynamicState& /*dyn_state*/) override
    {
        // Empty implementation
    }

    void ResetOverrideControl() override
    {
        // Empty implementation
    }

    void SetKinematicCommand(const aim::sim::vehicle_dynamics::KinematicState& /*kinematic_state*/) override
    {
        // Empty implementation
    }

    double GetTimeStepLimit() const override;

    double GetSimulatedTime() const override;

    double GetSignedSpeed() const override;

    const std::vector<aim::sim::vehicle_dynamics::RoadPointsInput>& GetContactPoints() override;

    void SetRoadPoints(const std::vector<aim::sim::vehicle_dynamics::RoadPointAndId>& road_points) override;

    uint32_t GetNumberOfSections() const override;

    const aim::sim::vehicle_dynamics::ISection& GetSection(const uint32_t /*section_id*/) const override;

    uint32_t GetNumberOfBearingedParts(const uint32_t /*section_id*/ = 0) const override;

    const aim::sim::vehicle_dynamics::IRotatingPart& GetBearingedPart(const uint32_t bearinged_part_id, const uint32_t /*section_id*/ = 0) const override;

    const glm::dmat4x4& GetStablePom(const uint32_t /*section_id*/ = 0) const override;

    double GetNominalLevelOfReferencePoint() const override;

    bool IsBrakeLightOn() const override
    {
        return false;//Not implemented
    }

private:
    Chassis chassis;
    std::vector<Wheel> m_wheels;
    std::vector<aim::sim::vehicle_dynamics::RoadPointsInput> m_contact_points;

    std::shared_ptr<network::UdpSocket> m_udp_socket;
    network::SocketManager m_socket_manager;

    aim::sim::vehicle_dynamics::KinematicState m_initial_state;
    bool m_communication_initialized{false};
    std::atomic_flag m_wait_for_step_finished;
    double m_longitudinal_command{ 0 };
    double m_lateral_command{ 0 };
    std::atomic<double> m_time_step{ 0 };
    double m_simulated_time{ 0 };
    double m_nominal_level_of_reference_point{ 0.4 };
    aim::sim::vehicle_dynamics::VehicleGear m_gear = aim::sim::vehicle_dynamics::VehicleGear::Drive;
};

}  // namespace aim::sim::example::vehicle_dynamics
