/*
Copyright 2025, AIMOTIVE

This software is aiMotive Kft ("AIMOTIVE") copyrighted materials, and your use is governed by the
express license under which they were provided to you ("License"), either under End User License Agreement,
or Software License Agreement for the use of aiSim as the case may be.
*/

#pragma once

#include <aimotive/simulator/ego_vehicle/i_ego_vehicle.h>
#include <aimotive/simulator/sensors/common/i_sensor.h>
#include <aimotive/simulator/simulation/i_simulation.h>
#include <aimotive/simulator/network/interface/init_synchronizer.h>

#include <example/driving/minimal_driving/interface/minimal_driving_messages.h>

namespace example::driving::minimal_driving {

/// @brief Example implementation of a driving plugin
class MinimalDriving : public aim::sim::sensors::common::ISensor
{
public:
    /// @brief Constructor for creating the minimal driving plugin
    /// @param [in] name Name of the plugin
    /// @param [in] simulation Interface for accessing simulation level functions
    /// @param [in] ego_vehicle Interface for accessing ego-vehicle functions
    MinimalDriving(std::string name, aim::sim::simulation::ISimulation* simulation, aim::sim::ego_vehicle::IEgoVehicle* ego_vehicle);

    /// @brief Destructor
    ~MinimalDriving() override;

    using Serializer = aim::sim::network::BinarySerializer;
    using Connection = Serializer::Connection;

    ///
    /// @brief
    ///     Get the sensor's endpoint
    ///
    /// @returns
    ///     TCP endpoint that is used for network communication
    ///
    aim::sim::network::TcpUdpEndpoint GetEndpoint() const override;

protected:
    /// @brief Handle init request
    /// @param [in] connection Connection
    /// @param [in] req Init request
    void HandleInitRequest(std::shared_ptr<Connection> connection, interface::InitRequest req);

    /// @brief Handle get config request
    /// @param [in] connection Connection
    /// @param [in] req Get config request
    void HandleGetConfigRequest(std::shared_ptr<Connection> connection, interface::GetConfigRequest);

    /// @brief Handle interface down
    void HandleInterfaceDown();

    ///
    /// @brief
    ///     Initializes the sensor after everything is loaded
    ///
    void Start() override;

    ///
    /// @brief
    ///     This callback will be called before world update. Ego vehicle control can be made in this callback
    ///
    /// @note
    ///     This function is called back before all world update
    ///
    void Drive() override;

    ///
    /// \brief
    ///     This callback allows subsystems to prepare for sensors.
    ///
    /// @note
    ///     This function will be called before capture.
    ///
    void RequestCapture() override;

    ///
    /// @brief
    ///     Calculate sensor data
    ///
    /// @note
    ///     This function is called during each step to provide sensor output continuously
    ///
    void Capture() override;

    ///
    /// @brief
    ///     Calculate visualization data
    ///
    /// @note
    ///     This function is called in every step in order to provide sensor visualization continuously
    ///
    void Visualize() const override;

    ///
    /// @brief
    ///     Publish sensor data for all subscribers
    ///
    void Send() override;

    /// @brief Create sensor step context
    std::shared_ptr<aim::sim::simulation::SensorStepContext> CreateSensorStepContext() override;

protected:
    std::string m_name;                                 ///< Name of the plugin
    aim::sim::simulation::ISimulation* m_simulation;    ///< Interface for accessing simulation level functions
    aim::sim::ego_vehicle::IEgoVehicle* m_ego_vehicle;  ///< Interface for accessing ego-vehicle functions

    std::unique_ptr<Serializer> m_serializer;  ///< Serializer for the plugin

    interface::Config m_config;  ///< Configuration of the plugin

    aim::sim::network::InitSynchronizer m_init_sync;  ///< Init synchronizer
};
}
