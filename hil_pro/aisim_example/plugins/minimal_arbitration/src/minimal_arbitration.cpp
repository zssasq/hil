/*
Copyright 2025, AIMOTIVE

This software is aiMotive Kft ("AIMOTIVE") copyrighted materials, and your use is governed by the
express license under which they were provided to you ("License"), either under End User License Agreement,
or Software License Agreement for the use of aiSim as the case may be.
*/

#include <example/arbitration/minimal_arbitration/minimal_arbitration.h>
#include <aimotive/simulator/ego_vehicle/i_ego_vehicle.h>
#include <aimotive/trafficlib/base/i_driver.h>

#include <aimotive/simulator/simulation/i_simulation.h>
#include <aimotive/simulator/sensors/common/i_sensor.h>
#include <aimotive/simulator/sensors/common/sensor_factory.h>
#include <aimotive/simulator/logger/logger.h>

using namespace aim::sim;
namespace example::arbitration::minimal_arbitration {

constexpr float g_aeb_threshold = -35.f;

extern "C" {
aim::sim::SensorFactory minimal_arbitration_factory =
    [](std::string name, aim::sim::simulation::ISimulation* simulation, aim::sim::ego_vehicle::IEgoVehicle* ego_vehicle)
{ return std::make_unique<MinimalArbitration>(name, simulation, ego_vehicle); };
}

MinimalArbitration::MinimalArbitration(std::string name, simulation::ISimulation* simulation, ego_vehicle::IEgoVehicle* ego_vehicle)
    : m_name(name)
    , m_simulation(simulation)
    , m_ego_vehicle(ego_vehicle)
    , m_serializer(std::make_unique<Serializer>(std::move(name), *m_simulation->GetSocketManager(), [this]() { HandleInterfaceDown(); }))
{
    m_serializer->SubscribeToRequest(this, &MinimalArbitration::HandleInitRequest);
    m_serializer->StartListening(m_simulation->GetMainInterface());

    m_ego_vehicle->GetVehicle()->SetArbitration(this);

    Init();
}

MinimalArbitration::MinimalArbitration()
{
    Init();
}

void MinimalArbitration::Init()
{
    aim::Traffic::EngageModeSettings scenario_engage_mode;

    scenario_engage_mode.LateralEnabled = true;
    scenario_engage_mode.LongitudinalEnabled = true;
    scenario_engage_mode.LongitudinalMods.UseAccelDecel = true;
    scenario_engage_mode.LongitudinalMods.UseEmergencyBrake = true;

    m_driver_engage_map[GetScenarioDriverID()].first = scenario_engage_mode;
}

std::string MinimalArbitration::GetName() const
{
    return m_name;
}

void MinimalArbitration::SetVehicle(aim::Traffic::IVehicle* vehicle)
{
    m_vehicle = vehicle;
}

void MinimalArbitration::SetOnEngageModeChangedFunc(std::function<void(const aim::Traffic::EngageModeSettings&)> on_engage_mode_changed_func)
{
    m_on_engage_mode_changed_func = on_engage_mode_changed_func;
}

const std::string MinimalArbitration::GetScenarioDriverID() const
{
    return "scenario_driver_id";
}

aim::Traffic::EngageModeSettings MinimalArbitration::GetEngageModes() const
{
    return m_enabled_engage_modes;
}

std::optional<aim::Traffic::EngageModeSettings> MinimalArbitration::GetEngageModeForDriver(const std::string& driver_id) const
{
    auto it = m_driver_engage_map.find(driver_id);
    return it == m_driver_engage_map.end() ? std::nullopt : std::optional<aim::Traffic::EngageModeSettings>(it->second.first);
}

void MinimalArbitration::SetEngageMode(const aim::Traffic::EngageModeSettings& engage_mode, const std::string& driver_id)
{
    //// Note:
    //// Handles only one scenario and one non-scenario driver engage.
    //// Engage-disengage scenario driving functions are automatic based on the engaged non-scenario driver.

    // Exit if we want to engage scenario
    if (driver_id == GetScenarioDriverID())
    {
        throw aim::sim::AimSimException("Set engage mode for scenario driver is not allowed!");
    }

    // Get ID of current non-scenario driver
    std::string ex_driver;
    for (const auto& [current_driver_id, current_values] : m_driver_engage_map)
    {
        if (current_driver_id != GetScenarioDriverID())
        {
            ex_driver = current_driver_id;
        }
    }

    // Check if engage changed
    if ((m_driver_engage_map[ex_driver].first == engage_mode) && (ex_driver == driver_id))
    {
        SIM_TRACE("Engage is not succeeded: already engaged.");
        return;
    }

    // Add new non-scenario driver
    m_driver_engage_map.erase(ex_driver);
    if (!engage_mode.IsEmpty())
    {
        m_driver_engage_map[driver_id].first = engage_mode;
    }

    // Update scenario features
    for (auto& [current_driver_id, current_values] : m_driver_engage_map)
    {
        if (current_driver_id == GetScenarioDriverID())
        {
            current_values.first.LateralEnabled = !engage_mode.LateralEnabled;
            current_values.first.LongitudinalEnabled = !engage_mode.LongitudinalEnabled;
            current_values.first.LongitudinalMods.UseAccelDecel = !engage_mode.LongitudinalMods.UseAccelDecel;
            current_values.first.LongitudinalMods.UseEmergencyBrake = !engage_mode.LongitudinalMods.UseEmergencyBrake;
        }
    }

    // On change call other classes' methods
    if (m_vehicle)
    {
        m_vehicle->GetDriver().OnEngageModeChanged(engage_mode);
    }

    if (m_on_engage_mode_changed_func)
    {
        m_on_engage_mode_changed_func(engage_mode);
    }

    SIM_INFO(
        "Engage mode for driver '{}' set, lat: {}, lon: {}, emergency brake: {}", driver_id, engage_mode.LateralEnabled, engage_mode.LongitudinalEnabled,
        engage_mode.LongitudinalMods.UseEmergencyBrake);

    // On change update m_enabled_engage_modes
    m_enabled_engage_modes = engage_mode;

    // Clear m_actual_control_values
    m_actual_control_values.m_is_control_active = std::nullopt;
    m_actual_control_values.m_emergency_brake_active = std::nullopt;
    // Lateral
    m_actual_control_values.m_raw_curvature = std::nullopt;
    m_actual_control_values.m_curvature = std::nullopt;
    m_actual_control_values.m_steering_torque = std::nullopt;
    m_actual_control_values.m_steering_angle = std::nullopt;
    m_actual_control_values.m_trajectory_delta = std::nullopt;
    // Longitudinal
    m_actual_control_values.m_acceleration = std::nullopt;
    m_actual_control_values.m_acceleration_gradient = std::nullopt;
    m_actual_control_values.m_throttle = std::nullopt;
    m_actual_control_values.m_throttle_mode = utils::AccelerationUnit::None;
    m_actual_control_values.m_emergency_brake_throttle = std::nullopt;
    m_actual_control_values.m_emergency_brake_throttle_mode = utils::AccelerationUnit::None;
    m_actual_control_values.m_desired_speed = std::nullopt;
}

void MinimalArbitration::CalcControlValues()
{
    //// Note:
    //// GetScenarioOverridesSteering() and GetScenarioOverridesThrottle() should be handled here

    // 1st step - fill up control values
    m_actual_control_values.m_is_control_active = false;

    for (const auto& [current_driver_id, control_values] : m_driver_engage_map)
    {
        auto& engage_mode = control_values.first;
        auto& current_control_values = control_values.second;

        if (current_driver_id != GetScenarioDriverID())
        {
            m_actual_control_values.m_is_control_active = true;
        }

        // Lateral
        if (engage_mode.LateralEnabled)
        {
            m_actual_control_values.m_raw_curvature = current_control_values.m_raw_curvature;
            m_actual_control_values.m_curvature = current_control_values.m_curvature;
            m_actual_control_values.m_steering_torque = current_control_values.m_steering_torque;
            m_actual_control_values.m_steering_angle = current_control_values.m_steering_angle;
        }

        // Longitudinal
        if (engage_mode.LongitudinalEnabled)
        {
            if (engage_mode.LongitudinalMods.UseAccelDecel)
            {
                m_actual_control_values.m_acceleration = current_control_values.m_acceleration;
                m_actual_control_values.m_acceleration_gradient = current_control_values.m_acceleration_gradient;
                m_actual_control_values.m_throttle = current_control_values.m_throttle;
                m_actual_control_values.m_throttle_mode = current_control_values.m_throttle_mode;
            }

            if (engage_mode.LongitudinalMods.UseEmergencyBrake)
            {
                m_actual_control_values.m_emergency_brake_throttle = current_control_values.m_emergency_brake_throttle;
                m_actual_control_values.m_emergency_brake_throttle_mode = current_control_values.m_emergency_brake_throttle_mode;
            }
        }
    }

    // 2nd step - AEB and DBW flags
    // Note: Engaged driver has control and AEB is active (for testing, we only allow it below 35 m/s^2, should be rewritten!)
    bool is_emergency_break_active = GetControlValues().m_emergency_brake_throttle.has_value() && GetEngageModes().LongitudinalEnabled
                                     && GetEngageModes().LongitudinalMods.UseEmergencyBrake
                                     && (GetControlValues().m_emergency_brake_throttle.value() < g_aeb_threshold);

    // Set aeb_start flag
    if (m_emergency_brake_active != is_emergency_break_active)
    {
        m_aeb_start = is_emergency_break_active;
        m_emergency_brake_active = is_emergency_break_active;
    }
    else
    {
        m_aeb_start = std::nullopt;
    }

    // Set deactivate_dbw flag
    if (m_emergency_brake_active && !m_allow_emergency_brake)
    {
        m_deactivate_dbw = true;
        m_emergency_brake_active = false;
    }
    else
    {
        m_deactivate_dbw = false;
    }

    m_actual_control_values.m_emergency_brake_active = m_emergency_brake_active;

    // 3rd step - clear input control values
    for (auto& [current_driver_id, control_values] : m_driver_engage_map)
    {
        auto& current_control_values = control_values.second;

        // Lateral
        current_control_values.m_raw_curvature = std::nullopt;
        current_control_values.m_curvature = std::nullopt;
        current_control_values.m_steering_torque = std::nullopt;
        current_control_values.m_steering_angle = std::nullopt;
        current_control_values.m_trajectory_delta = std::nullopt;
        // Longitudinal
        current_control_values.m_acceleration = std::nullopt;
        current_control_values.m_acceleration_gradient = std::nullopt;
        current_control_values.m_throttle = std::nullopt;
        current_control_values.m_throttle_mode = utils::AccelerationUnit::None;
        current_control_values.m_emergency_brake_throttle = std::nullopt;
        current_control_values.m_emergency_brake_throttle_mode = utils::AccelerationUnit::None;
        current_control_values.m_desired_speed = std::nullopt;
    }
}

const aim::sim::ActualControlValues MinimalArbitration::GetControlValues() const
{
    return m_actual_control_values;
}

bool MinimalArbitration::GetAllowOverrideVehicleDynamics() const
{
    return m_allow_override_vehicle_dynamics;
}

void MinimalArbitration::SetAllowOverrideVehicleDynamics(bool allow_override_vehicle_dynamics)
{
    m_allow_override_vehicle_dynamics = allow_override_vehicle_dynamics;
}

LateralControl MinimalArbitration::GetLateralControl()
{
    // Default return value (invalid input)
    LateralControl control = { LateralControlMode::None, std::nullopt, std::nullopt };

    // Scenario drives or overrides lateral control with steering wheel angle
    if (GetControlValues().m_steering_angle.has_value() && (GetScenarioOverridesSteering() || !GetEngageModes().LateralEnabled))
    {
        control.mode = LateralControlMode::SteeringWheelAngle;
        control.value = static_cast<double>(GetControlValues().m_steering_angle.value());
    }
    // Scenario drives with curvature
    else if (!GetEngageModes().LateralEnabled && GetControlValues().m_raw_curvature.has_value())
    {
        control.mode = LateralControlMode::ScenarioCurvature;
        control.curvature = GetControlValues().m_raw_curvature.value();
    }
    // Scenario drives with trajectory delta
    else if (!GetEngageModes().LateralEnabled && GetControlValues().m_trajectory_delta.has_value())
    {
        control.mode = LateralControlMode::TrajectoryDelta;
        control.value = GetControlValues().m_trajectory_delta.value();
    }
    // Engaged driver has control
    else if (GetControlValues().m_is_control_active.has_value() && GetControlValues().m_is_control_active.value() && GetEngageModes().LateralEnabled)
    {
        // Engaged driver drives with steering wheel torque
        if (GetControlValues().m_steering_torque.has_value())
        {
            control.mode = LateralControlMode::SteeringWheelTorque;
            control.value = static_cast<double>(GetControlValues().m_steering_torque.value());
        }
        // Engaged driver drives with curvature
        else if (GetControlValues().m_curvature.has_value())
        {
            control.mode = LateralControlMode::DriverCurvature;
            control.value = static_cast<double>(GetControlValues().m_curvature.value());
        }
        // Engaged driver drives with steering wheel angle
        else if (GetControlValues().m_steering_angle.has_value())
        {
            control.mode = LateralControlMode::SteeringWheelAngle;
            control.value = static_cast<double>(GetControlValues().m_steering_angle.value());
        }
    }

    return control;
}

void MinimalArbitration::SetCurvature(aim::Traffic::CurvatureControl& value, const std::string& driver_id)
{
    m_driver_engage_map[driver_id].second.m_raw_curvature = value;
}

void MinimalArbitration::SetCurvature(std::optional<float> value, const std::string& driver_id)
{
    m_driver_engage_map[driver_id].second.m_curvature = value;
}

void MinimalArbitration::SetSteeringTorque(std::optional<float> value, const std::string& driver_id)
{
    m_driver_engage_map[driver_id].second.m_steering_torque = value;
}

void MinimalArbitration::SetSteeringAngle(std::optional<float> value, const std::string& driver_id, bool force_execution)
{
    m_driver_engage_map[driver_id].second.m_steering_angle = value;

    if (driver_id == GetScenarioDriverID())
    {
        m_scenario_overrides_steering = force_execution;
    }
}

void MinimalArbitration::SetTrajectoryDelta(std::optional<float> value, const std::string& driver_id)
{
    m_driver_engage_map[driver_id].second.m_trajectory_delta = value;
}

void MinimalArbitration::SetDesiredSpeed(std::optional<float> value, const std::string& driver_id)
{
    m_driver_engage_map[driver_id].second.m_desired_speed = value;
}

bool MinimalArbitration::GetScenarioOverridesSteering() const
{
    return m_scenario_overrides_steering;
}

LongitudinalControl MinimalArbitration::GetLongitudinalControl()
{
    // Default return value (invalid input)
    // Sets aeb_start and deactivate_dbw fields
    LongitudinalControl control = { LongitudinalControlMode::None, std::nullopt, std::nullopt, std::nullopt, m_aeb_start, m_deactivate_dbw };

    // Scenario overrides longitudinal control with acceleration
    if (GetAllowOverrideVehicleDynamics() && GetControlValues().m_acceleration.has_value())
    {
        control.mode = LongitudinalControlMode::ScenarioAccelerationOverride;
        control.value = static_cast<double>(GetControlValues().m_acceleration.value());
    }
    // Scenario drives with throttle
    else if (GetControlValues().m_throttle.has_value() && (GetScenarioOverridesThrottle() || !GetEngageModes().LongitudinalEnabled))
    {
        control.mode = LongitudinalControlMode::ScenarioThrottle;
        control.value = static_cast<double>(GetControlValues().m_throttle.value());
    }
    // Scenario drives with acceleration
    else if (
        GetControlValues().m_acceleration.has_value() && (!GetEngageModes().LongitudinalEnabled || !GetEngageModes().LongitudinalMods.UseAccelDecel)
        && GetControlValues().m_emergency_brake_active.has_value() && !GetControlValues().m_emergency_brake_active.value())
    {
        control.mode = LongitudinalControlMode::ScenarioAcceleration;
        control.value = static_cast<double>(GetControlValues().m_acceleration.value());
        control.gradient = GetControlValues().m_acceleration_gradient;
    }
    // Scenario drives with desired speed
    else if (GetControlValues().m_desired_speed.has_value())
    {
        control.mode = LongitudinalControlMode::DesiredSpeed;
        control.value = static_cast<double>(GetControlValues().m_desired_speed.value());
    }
    // Engaged driver has the control
    else if (GetControlValues().m_is_control_active.has_value() && GetControlValues().m_is_control_active.value() && GetEngageModes().LongitudinalEnabled)
    {
        if (GetControlValues().m_emergency_brake_active.has_value() && GetControlValues().m_emergency_brake_active.value()
            && GetControlValues().m_emergency_brake_throttle.has_value())
        {
            SIM_INFO("Engaged driver has control and AEB is active");
            control.mode = LongitudinalControlMode::DriverEmergencyBreakThrottle;
            control.value = static_cast<double>(GetControlValues().m_emergency_brake_throttle.value());
            control.unit = GetControlValues().m_emergency_brake_throttle_mode;
        }
        // Engaged driver drives with throttle (normal operation)
        else if (GetControlValues().m_throttle.has_value() && GetEngageModes().LongitudinalMods.UseAccelDecel)
        {
            control.mode = LongitudinalControlMode::DriverThrottle;
            control.value = static_cast<double>(GetControlValues().m_throttle.value());
            control.unit = GetControlValues().m_throttle_mode;
        }
    }

    return control;
}

void MinimalArbitration::SetThrottle(
    std::optional<float> value,
    std::optional<utils::AccelerationUnit> unit,
    const std::string& driver_id,
    bool force_execution)
{
    m_driver_engage_map[driver_id].second.m_throttle = value;

    if (unit.has_value())
    {
        m_driver_engage_map[driver_id].second.m_throttle_mode = unit.value();
    }

    if (driver_id == GetScenarioDriverID())
    {
        m_scenario_overrides_throttle = force_execution;
    }
}

void MinimalArbitration::SetEmergencyThrottle(std::optional<float> value, utils::AccelerationUnit unit, const std::string& driver_id)
{
    m_driver_engage_map[driver_id].second.m_emergency_brake_throttle = value;
    m_driver_engage_map[driver_id].second.m_emergency_brake_throttle_mode = unit;
}

void MinimalArbitration::SetAllowEmergencyBrake(bool allow_emergency_brake)
{
    m_allow_emergency_brake = allow_emergency_brake;
}

bool MinimalArbitration::GetScenarioOverridesThrottle() const
{
    return m_scenario_overrides_throttle;
}

void MinimalArbitration::SetAcceleration(std::optional<float> acceleration, std::optional<float> acceleration_gradient, const std::string& driver_id)
{
    m_driver_engage_map[driver_id].second.m_acceleration = acceleration;
    m_driver_engage_map[driver_id].second.m_acceleration_gradient = acceleration_gradient;
}

void MinimalArbitration::Start()
{
    // Do nothing in Start
}

void MinimalArbitration::Drive()
{
    // Do nothing on Drive
}

void MinimalArbitration::RequestCapture()
{
}

void MinimalArbitration::Capture()
{
    // Do nothing on Capture
}

void MinimalArbitration::Visualize() const
{
    // Do nothing on Visualize
}

void MinimalArbitration::Send()
{
    // Do nothing on Send
}

std::shared_ptr<simulation::SensorStepContext> MinimalArbitration::CreateSensorStepContext()
{
    return {};
}

network::TcpUdpEndpoint MinimalArbitration::GetEndpoint() const
{
    return m_serializer->GetEndpoint();
}

void MinimalArbitration::HandleInitRequest(std::shared_ptr<Connection> connection, [[maybe_unused]] interface::InitRequest req)
{
    auto status = m_init_sync.Create(connection, interface::InitResponse{ "Double creation" });
    if (status != network::InitStatus::Uninitialized)
    {
        m_simulation->StopSimulation("Double initialization in " + m_name);
        return;
    }

    SIM_INFO("Arbitration plugin initialized: {}", m_name);
    interface::InitResponse resp;
    m_init_sync.Initialized(resp);
}

void MinimalArbitration::HandleInterfaceDown()
{
    m_simulation->StopSimulation(m_name + " interface down");
}

MinimalArbitration::~MinimalArbitration()
{
    SIM_INFO("{} destructed", GetName());
}

}
