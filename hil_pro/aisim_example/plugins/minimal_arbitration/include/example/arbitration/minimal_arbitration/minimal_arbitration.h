/*
Copyright 2025, AIMOTIVE

This software is aiMotive Kft ("AIMOTIVE") copyrighted materials, and your use is governed by the
express license under which they were provided to you ("License"), either under End User License Agreement,
or Software License Agreement for the use of aiSim as the case may be.
*/

#pragma once

#include <example/arbitration/minimal_arbitration/interface/minimal_arbitration_messages.h>
#include <aimotive/simulator/arbitration/common/i_arbitration.h>
#include <aimotive/simulator/sensors/common/i_sensor.h>
#include <aimotive/trafficlib/base/i_vehicle.h>
#include <aimotive/trafficlib/common/common.h>

#include <aimotive/simulator/network/interface/init_synchronizer.h>
#include <aimotive/simulator/network/interface/binary_serializer_client.h>

namespace aim::sim::simulation {

class ISimulation;

}

namespace aim::sim::ego_vehicle {

class IEgoVehicle;

}

namespace example::arbitration::minimal_arbitration {

/// @brief Example class of an arbitration implementation
class MinimalArbitration : public aim::sim::IArbitration, public aim::sim::sensors::common::ISensor
{
public:
    using Serializer = aim::sim::network::BinarySerializer;
    using Connection = Serializer::Connection;

    /// @brief Constructor
    /// @param [in] name Name of the plugin
    /// @param [in] simulation Interface for accessing simulation level functions
    /// @param [in] ego_vehicle Interface for accessing ego-vehicle functions
    MinimalArbitration(std::string name, aim::sim::simulation::ISimulation* simulation, aim::sim::ego_vehicle::IEgoVehicle* ego_vehicle);

    /// @brief Constructor for unit tests
    MinimalArbitration();

    /// @brief Destructor for unit tests
    ~MinimalArbitration();

    // Init

    /// @brief Initializes the scenario engage modes
    void Init();

    /// @brief
    ///     Returns unique name of arbitration plugin
    /// @return
    ///     Name of arbitration plugin
    std::string GetName() const override;

    /// @brief
    ///     Registers \ref aim::Traffic::IVehicle class into \ref IArbitration
    /// @param[in] vehicle
    ///     \ref aim::Traffic::IVehicle pointer
    void SetVehicle(aim::Traffic::IVehicle* vehicle) override;

    /// @brief
    ///     Registers a function from the outside of this class, which is called if there is any change in engage modes
    /// @param[in] on_engage_mode_changed
    ///     Function wrapper which is called from \ref SetEngageMode() function
    void SetOnEngageModeChangedFunc(std::function<void(const aim::Traffic::EngageModeSettings&)> on_engage_mode_changed_func) override;

    //// Common

    /// @brief
    ///     Returns the driver identifier of scenario
    /// @return
    ///     String of Driver ID
    const std::string GetScenarioDriverID() const override;

    // Engage

    /// @brief
    ///     Returns the current engage mode setting
    /// @return
    ///     Structure of enabled and disabled engage modes
    aim::Traffic::EngageModeSettings GetEngageModes() const override;

    /// @brief
    ///     Returns the engage mode structure of specific driver
    /// @param[in] driver_id
    ///     String identifier of driver
    /// @return
    ///    Structure of enabled and disabled engage modes of the driver, std::nullopt if driver is not engaged
    std::optional<aim::Traffic::EngageModeSettings> GetEngageModeForDriver(const std::string& driver_id) const override;

    /// @brief
    ///     Engages or disengages non-scenario drivers with specific engage settings
    /// @param[in] engage_mode
    ///     Structure of enabled and disabled engage modes
    /// @param[in] driver_id
    ///     String identifier of driver
    void SetEngageMode(const aim::Traffic::EngageModeSettings& engage_mode, const std::string& driver_id) override;

    // Control values

    /// @brief
    ///     Returns control values calculated by \ref CalcControlValues()
    /// @return
    ///     Structure of control values
    const aim::sim::ActualControlValues GetControlValues() const override;

    /// @brief Calculates the new control values
    void CalcControlValues() override;

    // Vehicle dynamics

    /// @brief
    ///     Sets if scenario overrides vehicle dynamics or not
    /// @param[in] allow_override_vehicle_dynamics
    ///     Input value
    void SetAllowOverrideVehicleDynamics(bool allow_override_vehicle_dynamics) override;


    /// @brief
    ///     Indicate if scenario overwrites vehicle dynamics
    /// @return
    ///     Overwrite active or not
    bool GetAllowOverrideVehicleDynamics() const override;

    //// Lateral

    /// @brief
    ///     Calculates and returns lateral control
    /// @return
    ///     Actual lateral control structure
    aim::sim::LateralControl GetLateralControl() override;

    /// @brief
    ///     Checks if scenario steering wheel angle override is active
    /// @return
    ///     Override active or not
    bool GetScenarioOverridesSteering() const override;

    // Curvature

    /// @brief
    ///     Sets curvature in \ref aim::Traffic::CurvatureControl format
    /// @param value
    ///     Curvature value in \ref aim::Traffic::CurvatureControl format
    /// @param driver_id
    ///     String identifier of driver
    void SetCurvature(aim::Traffic::CurvatureControl& value, const std::string& driver_id) override;

    /// @brief
    ///     Sets externally computed curvature
    /// @param value
    ///     Curvature in [1/m], positive value means counter-clockwise rotation
    /// @param driver_id
    ///     String identifier of driver
    void SetCurvature(std::optional<float> value, const std::string& driver_id) override;

    // Steering torque

    /// @brief
    ///     Sets externally computed steering torque
    /// @param value
    ///     Steering torque in [Nm], positive value means counter-clockwise rotation
    /// @param driver_id
    ///     String identifier of driver
    void SetSteeringTorque(std::optional<float> value, const std::string& driver_id) override;

    // Steering angle

    /// @brief
    ///     Sets rotate of steering wheel
    /// @param value
    ///     Angle in [rad] and positive angle means counter-clockwise rotation
    /// @param driver_id
    ///     String identifier of driver
    /// @param force_execution
    ///     Sets scenario steering wheel angle override; works only if driver_id is set to \ref GetScenarioDriverID(), otherwise force_execution is ignored
    void SetSteeringAngle(std::optional<float> value, const std::string& driver_id, bool force_execution = false) override;

    /// @brief
    ///     Sets trajectory delta
    /// @param value
    ///     distance in [m]
    /// @param driver_id
    ///     String identifier of driver
    void SetTrajectoryDelta(std::optional<float> value, const std::string& driver_id) override;

    /// @brief
    ///     Sets desired speed
    /// @param value
    ///     Speed in [km/h] and negative value means backwards movement
    /// @param driver_id
    ///     String identifier of driver
    void SetDesiredSpeed(std::optional<float> value, const std::string& driver_id) override;

    //// Longitudinal

    /// @brief
    ///     Calculates and returns longitudinal control
    /// @return
    ///     Actual longitudinal control structure
    aim::sim::LongitudinalControl GetLongitudinalControl() override;

    /// @brief
    ///     Checks if scenario throttle override is active
    /// @return
    ///     Override active or not
    bool GetScenarioOverridesThrottle() const override;

    // Throttle

    /// @brief
    ///     Sets pedal position or acceleration
    /// @param value
    ///         - if unit is \ref utils::AccelerationUnit::Mpss, sets the acceleration by [m/s^2] value
    ///         - if unit is \ref utils::AccelerationUnit::Original, sets the pedal position:
    ///             This value can be in range [-1.0...1.0]. In case of [0..1.0] range it means accelerator pedal position,
    ///             the range [0..-1.0] means break pedal position (-1.0 means the maximum position)
    /// @param unit
    ///     Unit of throttle value in \ref utils::AccelerationUnit
    /// @param driver_id
    ///     String identifier of driver
    /// @param force_execution
    ///     Sets scenario torque override; works only if driver_id is set to \ref GetScenarioDriverID(), otherwise force_execution is ignored
    void SetThrottle(
        std::optional<float> value,
        std::optional<aim::sim::utils::AccelerationUnit> unit,
        const std::string& driver_id,
        bool force_execution = false) override;

    // Emergency break throttle

    /// @brief
    ///     Sets pedal position or acceleration
    /// @param value
    ///         - if unit is \ref utils::AccelerationUnit::Mpss, sets the acceleration by [m/s^2] value
    ///         - if unit is \ref utils::AccelerationUnit::Original, sets the pedal position:
    ///             This value can be in range [-1.0...1.0]. In case of [0..1.0] range it means accelerator pedal position,
    ///             the range [0..-1.0] means break pedal position (-1.0 means the maximum position)
    /// @param unit
    ///     Unit of throttle value in \ref utils::AccelerationUnit
    /// @param driver_id
    ///     String identifier of driver
    void SetEmergencyThrottle(std::optional<float> value, aim::sim::utils::AccelerationUnit unit, const std::string& driver_id) override;

    /// @brief
    ///     Allows or denies emergency throttle
    /// @param allow_emergency_brake
    ///     Enabled or not
    void SetAllowEmergencyBrake(bool allow_emergency_brake) override;

    // Acceleration

    /// @brief
    ///     Sets acceleration and gradient value
    /// @param acceleration
    ///     Acceleration value [m/s^2]
    /// @param acceleration_gradient
    ///     Acceleration gradient [m/s^2 * 1/s]
    /// @param driver_id
    ///     String identifier of driver
    void SetAcceleration(std::optional<float> acceleration, std::optional<float> acceleration_gradient, const std::string& driver_id) override;

    ///
    /// @brief
    ///     Initializes the sensor after everything is loaded
    ///
    void Start() override;

    //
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

    ///
    /// @brief
    ///     Get the sensor's endpoint
    ///
    /// @returns
    ///     TCP endpoint that is used for network communication
    ///
    aim::sim::network::TcpUdpEndpoint GetEndpoint() const override;

    /// @brief Creates sensor step context
    std::shared_ptr<aim::sim::simulation::SensorStepContext> CreateSensorStepContext() override;

protected:
    std::string m_name;                                           ///< Name of the plugin
    aim::sim::simulation::ISimulation* m_simulation = nullptr;    ///< Interface for accessing simulation level functions
    aim::sim::ego_vehicle::IEgoVehicle* m_ego_vehicle = nullptr;  ///< Interface for accessing ego-vehicle functions
    std::unique_ptr<Serializer> m_serializer;                     ///< Serializer for the plugin
    aim::sim::network::InitSynchronizer m_init_sync;              ///< Init synchronizer

    /// @brief Handle InitRequest
    /// @param connection Connection
    /// @param req InitRequest
    void HandleInitRequest(std::shared_ptr<Connection> connection, interface::InitRequest req);

    /// @brief Handle InterfaceDown
    void HandleInterfaceDown();

private:
    aim::Traffic::IVehicle* m_vehicle = nullptr;  ///< pointer of Vehicle class
    std::function<void(const aim::Traffic::EngageModeSettings&)>
        m_on_engage_mode_changed_func;  ///< function wrapper which is called every time if engage mode changed

    std::map<std::string, std::pair<aim::Traffic::EngageModeSettings, aim::sim::ControlValues>>
        m_driver_engage_map;                                  ///< stores engage modes and input control parameters
    aim::Traffic::EngageModeSettings m_enabled_engage_modes;  ///< enabled engage modes after arbitration
    aim::sim::ActualControlValues m_actual_control_values;    ///< calculated control values after arbitration

    bool m_allow_override_vehicle_dynamics = false;  ///< flag of vehicle dynamics override
    bool m_scenario_overrides_steering = false;      ///< flag of scenario lateral override
    bool m_scenario_overrides_throttle = false;      ///< flag of scenario longitudinal override
    bool m_allow_emergency_brake = true;             ///< flag of emergency break enabling
    bool m_emergency_brake_active = false;           ///< flag of active emergency break
    std::optional<bool> m_aeb_start = std::nullopt;  ///< flag of AEB start / stop / keep status
    bool m_deactivate_dbw = false;                   ///< flag of DBW deactivation
};
}
