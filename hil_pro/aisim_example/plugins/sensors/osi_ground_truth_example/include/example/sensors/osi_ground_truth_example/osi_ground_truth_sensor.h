/*
Copyright 2025, AIMOTIVE

This software is aiMotive Kft ("AIMOTIVE") copyrighted materials, and your use is governed by the
express license under which they were provided to you ("License"), either under End User License Agreement,
or Software License Agreement for the use of aiSim as the case may be.
*/
#pragma once
#include <example/sensors/osi_ground_truth_example/interface/osi_ground_truth_sensor_messages.h>
#include <aimotive/simulator/sensors/common/hil_common.h>
#include <aimotive/simulator/sensors/common/sensor_component_base.h>
#ifndef __linux__
#pragma warning(push)
#pragma warning(disable : 4146)
#endif
#include <osi_groundtruth.pb.h>
#include <osi_sensordata.pb.h>
#include <osi_sensorview.pb.h>
#ifndef __linux__
#pragma warning(pop)
#endif
namespace aim::sim {
class ISensorAPI;
}

namespace aim::sim::simulation {
class ISimulation;
}

namespace aim::sim::ego_vehicle {
class IEgoVehicle;
}

namespace example::sensors::osi_ground_truth {
///
/// @brief
///     Server side object for the OSI ground truth sensor.
///
/// @details
///     OSI (Open Simulation Interface) sensor that provides standardized ground truth information from the simulation
///
class OSIGroundTruthSensor final
    : public aim::sim::sensors::common::AsyncInitSensor<interface::InitRequest, interface::GetConfigRequest, interface::SensorCapture>
{
public:
    ///
    /// @brief
    ///     Constructor
    ///
    /// @param [in] name Name of the sensor.
    /// @param [in] simulation Interface for accessing simulation level functions.
    /// @param [in] ego_vehicle Interface for accessing ego-vehicle functions.
    ///
    OSIGroundTruthSensor(std::string name, aim::sim::simulation::ISimulation* simulation, aim::sim::ego_vehicle::IEgoVehicle* ego_vehicle);
    ~OSIGroundTruthSensor() override;

private:
    void Capture(aim::sim::simulation::StepContext& ctx, SensorContext& s_ctx) override;
    void SendMsg(SensorContext& ctx) override;
    void CheckConfigAndCreateLocals(const interface::InitRequest& req, interface::InitResponse& resp) override;
    OSIGroundTruthSensor() = default;
    std::unique_ptr<const aim::sim::ISensorAPI> m_sensor_api;
    std::unique_ptr<aim::sim::UdpSender> m_udp_socket;
    std::stringstream m_os;
};

}
