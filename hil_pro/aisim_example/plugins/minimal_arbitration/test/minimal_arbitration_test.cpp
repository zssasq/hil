/*
Copyright 2025, AIMOTIVE

This software is aiMotive Kft ("AIMOTIVE") copyrighted materials, and your use is governed by the
express license under which they were provided to you ("License"), either under End User License Agreement,
or Software License Agreement for the use of aiSim as the case may be.
*/

#include <example/arbitration/minimal_arbitration/minimal_arbitration.h>
#include <gtest/gtest.h>

namespace example::arbitration::minimal_arbitration {

/// @brief Minimal arbitration test class
class TestMinimalArbitration : public MinimalArbitration, public testing::Test
{
public:
    /// @brief Constructor for the test
    TestMinimalArbitration()
        : MinimalArbitration()
    {
    }
};

using namespace aim;
using namespace aim::sim;

TEST_F(TestMinimalArbitration, Engage_and_disengagge)
{
    // Testing:
    // - SetEngageMode
    // - GetEngageModes
    // - GetEngageModeForDriver
    // - SetOnEngageModeChangedFunc

    //// Default engage mode

    aim::Traffic::EngageModeSettings engage_mode_0;

    aim::Traffic::EngageModeSettings scenario_engage_mode_0;
    scenario_engage_mode_0.LateralEnabled = true;
    scenario_engage_mode_0.LongitudinalEnabled = true;
    scenario_engage_mode_0.LongitudinalMods.UseAccelDecel = true;
    scenario_engage_mode_0.LongitudinalMods.UseEmergencyBrake = true;

    //// Driver 1 config

    std::string driver_id_1 = "driver1";
    aim::Traffic::EngageModeSettings engage_mode_1;
    engage_mode_1.LongitudinalEnabled = true;
    engage_mode_1.LongitudinalMods.UseAccelDecel = true;
    engage_mode_1.LongitudinalMods.UseEmergencyBrake = true;

    aim::Traffic::EngageModeSettings scenario_engage_mode_1;
    scenario_engage_mode_1.LateralEnabled = true;
    scenario_engage_mode_1.LongitudinalEnabled = false;
    scenario_engage_mode_1.LongitudinalMods.UseAccelDecel = false;
    scenario_engage_mode_1.LongitudinalMods.UseEmergencyBrake = false;

    //// Driver 2 config

    std::string driver_id_2 = "driver2";
    aim::Traffic::EngageModeSettings engage_mode_2;
    engage_mode_2.LateralEnabled = true;

    aim::Traffic::EngageModeSettings scenario_engage_mode_2;
    scenario_engage_mode_2.LateralEnabled = false;
    scenario_engage_mode_2.LongitudinalEnabled = true;
    scenario_engage_mode_2.LongitudinalMods.UseAccelDecel = true;
    scenario_engage_mode_2.LongitudinalMods.UseEmergencyBrake = true;

    //// Check if engage mode changed

    bool engage_changed = false;
    SetOnEngageModeChangedFunc([&engage_changed]([[maybe_unused]] const auto& engage_mode) { engage_changed = true; });

    //// Get default values - scenario has control

    ASSERT_EQ(GetEngageModes() == engage_mode_0, true);
    ASSERT_EQ(GetEngageModeForDriver(GetScenarioDriverID()).value() == scenario_engage_mode_0, true);
    ASSERT_EQ(GetEngageModeForDriver(driver_id_1).has_value(), false);
    ASSERT_EQ(GetEngageModeForDriver(driver_id_2).has_value(), false);

    //// Try to engage scenario - failed, because engaging scenario is not allowed

    engage_changed = false;
    ASSERT_ANY_THROW(SetEngageMode(scenario_engage_mode_0, GetScenarioDriverID()));
    ASSERT_EQ(GetEngageModes() == engage_mode_0, true);
    ASSERT_EQ(GetEngageModeForDriver(GetScenarioDriverID()).value() == scenario_engage_mode_0, true);
    ASSERT_EQ(GetEngageModeForDriver(driver_id_1).has_value(), false);
    ASSERT_EQ(GetEngageModeForDriver(driver_id_2).has_value(), false);
    ASSERT_EQ(engage_changed, false);

    //// Engage driver 1 - driver 1 gets longitudinal control, scenario has lateral control only

    engage_changed = false;
    ASSERT_NO_THROW(SetEngageMode(engage_mode_1, driver_id_1));
    ASSERT_EQ(engage_changed, true);
    ASSERT_EQ(GetEngageModes() == engage_mode_1, true);
    ASSERT_EQ(GetEngageModeForDriver(GetScenarioDriverID()).value() == scenario_engage_mode_1, true);
    ASSERT_EQ(GetEngageModeForDriver(driver_id_1).value() == engage_mode_1, true);
    ASSERT_EQ(GetEngageModeForDriver(driver_id_2).has_value(), false);

    //// Engage driver 1 again - no changes

    engage_changed = false;
    ASSERT_NO_THROW(SetEngageMode(engage_mode_1, driver_id_1));
    ASSERT_EQ(engage_changed, false);
    ASSERT_EQ(GetEngageModes() == engage_mode_1, true);
    ASSERT_EQ(GetEngageModeForDriver(GetScenarioDriverID()).value() == scenario_engage_mode_1, true);
    ASSERT_EQ(GetEngageModeForDriver(driver_id_1).value() == engage_mode_1, true);
    ASSERT_EQ(GetEngageModeForDriver(driver_id_2).has_value(), false);

    //// Engage driver 2 - disengages driver 1, driver 2 gets lateral control, scenario has longitudinal control only

    engage_changed = false;
    ASSERT_NO_THROW(SetEngageMode(engage_mode_2, driver_id_2));
    ASSERT_EQ(engage_changed, true);
    ASSERT_EQ(GetEngageModes() == engage_mode_2, true);
    ASSERT_EQ(GetEngageModeForDriver(GetScenarioDriverID()).value() == scenario_engage_mode_2, true);
    ASSERT_EQ(GetEngageModeForDriver(driver_id_1).has_value(), false);
    ASSERT_EQ(GetEngageModeForDriver(driver_id_2).value() == engage_mode_2, true);

    //// Disengage driver 2 - scenario gets all of control back

    engage_changed = false;
    ASSERT_NO_THROW(SetEngageMode(engage_mode_0, driver_id_2));
    ASSERT_EQ(engage_changed, true);
    ASSERT_EQ(GetEngageModes() == engage_mode_0, true);
    ASSERT_EQ(GetEngageModeForDriver(GetScenarioDriverID()).value() == scenario_engage_mode_0, true);
    ASSERT_EQ(GetEngageModeForDriver(driver_id_1).has_value(), false);
    ASSERT_EQ(GetEngageModeForDriver(driver_id_2).has_value(), false);
}

TEST_F(TestMinimalArbitration, Control_values)
{
    // Testing:
    // - CalcControlValues
    // - GetControlValues
    // - SetCurvature
    // - SetSteeringTorque
    // - SetSteeringAngle
    // - SetAcceleration
    // - SetThrottle
    // - SetEmergencyThrottle
    // - SetAllowEmergencyBrake

    //// Scenario config

    aim::Traffic::EngageModeSettings engage_mode_0;

    // Lateral
    float curvature_0 = 0.1f;
    float steering_torque_0 = 1.2f;
    float steering_0 = 2.3f;
    // Longitudinal
    float acceleration_0 = 3.4f;
    float acceleration_gradient_0 = 4.5f;
    float throttle_0 = 5.6f;
    utils::AccelerationUnit throttle_mode_0 = utils::AccelerationUnit::Original;
    float emergency_brake_throttle_0 = -67.8f;
    utils::AccelerationUnit emergency_brake_throttle_mode_0 = utils::AccelerationUnit::Original;

    //// Driver 1 config

    std::string driver_id_1 = "driver1";

    aim::Traffic::EngageModeSettings engage_mode_1;
    engage_mode_1.LateralEnabled = true;

    // Lateral
    float curvature_1 = curvature_0 + 0.1f;
    float steering_torque_1 = steering_torque_0 + 0.1f;
    float steering_1 = steering_0 + 0.1f;

    //// Driver 2 config

    std::string driver_id_2 = "driver2";

    aim::Traffic::EngageModeSettings engage_mode_2;
    engage_mode_2.LongitudinalEnabled = true;
    engage_mode_2.LongitudinalMods.UseAccelDecel = true;
    engage_mode_2.LongitudinalMods.UseEmergencyBrake = true;

    // Longitudinal
    float acceleration_2 = acceleration_0 + 0.2f;
    float acceleration_gradient_2 = acceleration_gradient_0 + 0.2f;
    float throttle_2 = throttle_0 + 0.2f;
    utils::AccelerationUnit throttle_mode_2 = utils::AccelerationUnit::Original;
    float emergency_brake_throttle_2 = emergency_brake_throttle_0 - 0.2f;
    utils::AccelerationUnit emergency_brake_throttle_mode_2 = utils::AccelerationUnit::Original;

    //// Check default control values - no control parameters has a valid value

    ASSERT_EQ(GetControlValues().m_is_control_active.has_value(), false);
    // Lateral
    ASSERT_EQ(GetControlValues().m_curvature.has_value(), false);
    ASSERT_EQ(GetControlValues().m_steering_torque.has_value(), false);
    ASSERT_EQ(GetControlValues().m_steering_angle.has_value(), false);
    // Longitudinal
    ASSERT_EQ(GetControlValues().m_acceleration.has_value(), false);
    ASSERT_EQ(GetControlValues().m_acceleration_gradient.has_value(), false);
    ASSERT_EQ(GetControlValues().m_throttle.has_value(), false);
    ASSERT_EQ(GetControlValues().m_throttle_mode, utils::AccelerationUnit::None);
    ASSERT_EQ(GetControlValues().m_emergency_brake_throttle.has_value(), false);
    ASSERT_EQ(GetControlValues().m_emergency_brake_throttle_mode, utils::AccelerationUnit::None);
    ASSERT_EQ(GetControlValues().m_emergency_brake_active.has_value(), false);
    // Flags
    ASSERT_EQ(GetLongitudinalControl().aeb_start.has_value(), false);
    ASSERT_EQ(GetLongitudinalControl().deactivate_dbw, false);

    //// Recalculate control values - still nothing has valid value because they were not set

    CalcControlValues();

    ASSERT_EQ(GetControlValues().m_is_control_active, false);
    // Lateral
    ASSERT_EQ(GetControlValues().m_curvature.has_value(), false);
    ASSERT_EQ(GetControlValues().m_steering_torque.has_value(), false);
    ASSERT_EQ(GetControlValues().m_steering_angle.has_value(), false);
    // Longitudinal
    ASSERT_EQ(GetControlValues().m_acceleration.has_value(), false);
    ASSERT_EQ(GetControlValues().m_acceleration_gradient.has_value(), false);
    ASSERT_EQ(GetControlValues().m_throttle.has_value(), false);
    ASSERT_EQ(GetControlValues().m_throttle_mode, utils::AccelerationUnit::None);
    ASSERT_EQ(GetControlValues().m_emergency_brake_throttle.has_value(), false);
    ASSERT_EQ(GetControlValues().m_emergency_brake_throttle_mode, utils::AccelerationUnit::None);
    ASSERT_EQ(GetControlValues().m_emergency_brake_active, false);

    //// Scenario has full control

    // Update scenario control parameters

    // Lateral
    SetCurvature(curvature_0, GetScenarioDriverID());
    SetSteeringTorque(steering_torque_0, GetScenarioDriverID());
    SetSteeringAngle(steering_0, GetScenarioDriverID());
    // Longitudinal
    SetAcceleration(acceleration_0, acceleration_gradient_0, GetScenarioDriverID());
    SetThrottle(throttle_0, throttle_mode_0, GetScenarioDriverID());
    SetEmergencyThrottle(emergency_brake_throttle_0, emergency_brake_throttle_mode_0, GetScenarioDriverID());

    // But control parameters have no effect, because no recalculation happened

    ASSERT_EQ(GetControlValues().m_is_control_active, false);
    // Lateral
    ASSERT_EQ(GetControlValues().m_curvature.has_value(), false);
    ASSERT_EQ(GetControlValues().m_steering_torque.has_value(), false);
    ASSERT_EQ(GetControlValues().m_steering_angle.has_value(), false);
    // Longitudinal
    ASSERT_EQ(GetControlValues().m_acceleration.has_value(), false);
    ASSERT_EQ(GetControlValues().m_acceleration_gradient.has_value(), false);
    ASSERT_EQ(GetControlValues().m_throttle.has_value(), false);
    ASSERT_EQ(GetControlValues().m_throttle_mode, utils::AccelerationUnit::None);
    ASSERT_EQ(GetControlValues().m_emergency_brake_throttle.has_value(), false);
    ASSERT_EQ(GetControlValues().m_emergency_brake_throttle_mode, utils::AccelerationUnit::None);
    ASSERT_EQ(GetControlValues().m_emergency_brake_active, false);

    // Recalculate control values - previously set control parameters now take effect

    CalcControlValues();

    ASSERT_EQ(GetControlValues().m_is_control_active, false);
    // Lateral
    ASSERT_FLOAT_EQ(GetControlValues().m_curvature.value(), curvature_0);
    ASSERT_FLOAT_EQ(GetControlValues().m_steering_torque.value(), steering_torque_0);
    ASSERT_FLOAT_EQ(GetControlValues().m_steering_angle.value(), steering_0);
    // Longitudinal
    ASSERT_FLOAT_EQ(GetControlValues().m_acceleration.value(), acceleration_0);
    ASSERT_FLOAT_EQ(GetControlValues().m_acceleration_gradient.value(), acceleration_gradient_0);
    ASSERT_FLOAT_EQ(GetControlValues().m_throttle.value(), throttle_0);
    ASSERT_EQ(GetControlValues().m_throttle_mode, throttle_mode_0);
    ASSERT_FLOAT_EQ(GetControlValues().m_emergency_brake_throttle.value(), emergency_brake_throttle_0);
    ASSERT_EQ(GetControlValues().m_emergency_brake_throttle_mode, emergency_brake_throttle_mode_0);
    ASSERT_EQ(GetControlValues().m_emergency_brake_active, false);

    //// Engage driver 1 - scenario has longitudinal, driver 1 has lateral control

    ASSERT_NO_THROW(SetEngageMode(engage_mode_1, driver_id_1));

    // Lateral
    SetCurvature(curvature_1, driver_id_1);
    SetSteeringTorque(steering_torque_1, driver_id_1);
    SetSteeringAngle(steering_1, driver_id_1);
    // Longitudinal
    SetAcceleration(acceleration_0, acceleration_gradient_0, GetScenarioDriverID());
    SetThrottle(throttle_0, throttle_mode_0, GetScenarioDriverID());
    SetEmergencyThrottle(emergency_brake_throttle_0, emergency_brake_throttle_mode_0, GetScenarioDriverID());

    ASSERT_EQ(GetControlValues().m_is_control_active.has_value(), false);
    // Lateral
    ASSERT_EQ(GetControlValues().m_curvature.has_value(), false);
    ASSERT_EQ(GetControlValues().m_steering_torque.has_value(), false);
    ASSERT_EQ(GetControlValues().m_steering_angle.has_value(), false);
    // Longitudinal
    ASSERT_EQ(GetControlValues().m_acceleration.has_value(), false);
    ASSERT_EQ(GetControlValues().m_acceleration_gradient.has_value(), false);
    ASSERT_EQ(GetControlValues().m_throttle.has_value(), false);
    ASSERT_EQ(GetControlValues().m_throttle_mode, utils::AccelerationUnit::None);
    ASSERT_EQ(GetControlValues().m_emergency_brake_throttle.has_value(), false);
    ASSERT_EQ(GetControlValues().m_emergency_brake_throttle_mode, utils::AccelerationUnit::None);
    ASSERT_EQ(GetControlValues().m_emergency_brake_active.has_value(), false);

    CalcControlValues();

    ASSERT_EQ(GetControlValues().m_is_control_active, true);
    // Lateral
    ASSERT_FLOAT_EQ(GetControlValues().m_curvature.value(), curvature_1);
    ASSERT_FLOAT_EQ(GetControlValues().m_steering_torque.value(), steering_torque_1);
    ASSERT_FLOAT_EQ(GetControlValues().m_steering_angle.value(), steering_1);
    // Longitudinal
    ASSERT_FLOAT_EQ(GetControlValues().m_acceleration.value(), acceleration_0);
    ASSERT_FLOAT_EQ(GetControlValues().m_acceleration_gradient.value(), acceleration_gradient_0);
    ASSERT_FLOAT_EQ(GetControlValues().m_throttle.value(), throttle_0);
    ASSERT_EQ(GetControlValues().m_throttle_mode, throttle_mode_0);
    ASSERT_FLOAT_EQ(GetControlValues().m_emergency_brake_throttle.value(), emergency_brake_throttle_0);
    ASSERT_EQ(GetControlValues().m_emergency_brake_throttle_mode, emergency_brake_throttle_mode_0);
    ASSERT_EQ(GetControlValues().m_emergency_brake_active, false);

    //// Engage driver 2 - scenario has lateral, driver 2 has longitudinal control

    ASSERT_NO_THROW(SetEngageMode(engage_mode_2, driver_id_2));

    // Lateral
    SetCurvature(curvature_0, GetScenarioDriverID());
    SetSteeringTorque(steering_torque_0, GetScenarioDriverID());
    SetSteeringAngle(steering_0, GetScenarioDriverID());
    // Longitudinal
    SetAcceleration(acceleration_2, acceleration_gradient_2, driver_id_2);
    SetThrottle(throttle_2, throttle_mode_2, driver_id_2);
    SetEmergencyThrottle(emergency_brake_throttle_2, emergency_brake_throttle_mode_2, driver_id_2);

    CalcControlValues();

    ASSERT_EQ(GetControlValues().m_is_control_active, true);
    // Lateral
    ASSERT_FLOAT_EQ(GetControlValues().m_curvature.value(), curvature_0);
    ASSERT_FLOAT_EQ(GetControlValues().m_steering_torque.value(), steering_torque_0);
    ASSERT_FLOAT_EQ(GetControlValues().m_steering_angle.value(), steering_0);
    // Longitudinal
    ASSERT_FLOAT_EQ(GetControlValues().m_acceleration.value(), acceleration_2);
    ASSERT_FLOAT_EQ(GetControlValues().m_acceleration_gradient.value(), acceleration_gradient_2);
    ASSERT_FLOAT_EQ(GetControlValues().m_throttle.value(), throttle_2);
    ASSERT_EQ(GetControlValues().m_throttle_mode, throttle_mode_2);
    ASSERT_FLOAT_EQ(GetControlValues().m_emergency_brake_throttle.value(), emergency_brake_throttle_2);
    ASSERT_EQ(GetControlValues().m_emergency_brake_throttle_mode, emergency_brake_throttle_mode_2);
    ASSERT_EQ(GetControlValues().m_emergency_brake_active, true);

    //// Disable AEB

    // Disable AEB by setting emergency break throttle to positive value
    SetEmergencyThrottle(-1.f * emergency_brake_throttle_2, emergency_brake_throttle_mode_2, driver_id_2);
    CalcControlValues();
    ASSERT_FLOAT_EQ(GetControlValues().m_emergency_brake_throttle.value(), -1.f * emergency_brake_throttle_2);
    ASSERT_EQ(GetControlValues().m_emergency_brake_throttle_mode, emergency_brake_throttle_mode_2);
    ASSERT_EQ(GetControlValues().m_emergency_brake_active, false);

    // Disable AEB by setting emergency break throttle to 0.0
    SetEmergencyThrottle(0.0f, emergency_brake_throttle_mode_2, driver_id_2);
    CalcControlValues();
    ASSERT_FLOAT_EQ(GetControlValues().m_emergency_brake_throttle.value(), 0.0f);
    ASSERT_EQ(GetControlValues().m_emergency_brake_throttle_mode, emergency_brake_throttle_mode_2);
    ASSERT_EQ(GetControlValues().m_emergency_brake_active, false);

    //// Test AEB start-stop flag

    // Reset AEB start-stop flag
    ASSERT_NO_THROW(SetEngageMode(engage_mode_0, driver_id_1));
    ASSERT_NO_THROW(SetEngageMode(engage_mode_2, driver_id_2));
    SetEmergencyThrottle(0.0f, emergency_brake_throttle_mode_0, driver_id_2);
    CalcControlValues();
    CalcControlValues();
    ASSERT_EQ(GetLongitudinalControl().aeb_start.has_value(), false);

    // Start AEB
    SetEmergencyThrottle(emergency_brake_throttle_0, emergency_brake_throttle_mode_0, driver_id_2);
    CalcControlValues();
    ASSERT_EQ(GetLongitudinalControl().aeb_start.value(), true);

    SetEmergencyThrottle(emergency_brake_throttle_0, emergency_brake_throttle_mode_0, driver_id_2);
    CalcControlValues();
    ASSERT_EQ(GetLongitudinalControl().aeb_start.has_value(), false);

    // Stop AEB
    SetEmergencyThrottle(0.0f, emergency_brake_throttle_mode_0, driver_id_2);
    CalcControlValues();
    ASSERT_EQ(GetLongitudinalControl().aeb_start.value(), false);

    //// Test Deactivate DBW flag

    // Default value
    ASSERT_EQ(GetLongitudinalControl().deactivate_dbw, false);

    //  Don't deactivate DBW
    SetEmergencyThrottle(emergency_brake_throttle_0, emergency_brake_throttle_mode_0, driver_id_2);
    CalcControlValues();
    ASSERT_EQ(GetLongitudinalControl().deactivate_dbw, false);

    // Deactivate DBW
    SetEmergencyThrottle(emergency_brake_throttle_0, emergency_brake_throttle_mode_0, driver_id_2);
    SetAllowEmergencyBrake(false);
    CalcControlValues();
    ASSERT_EQ(GetLongitudinalControl().deactivate_dbw, true);

    // Don't deactivate DBW
    SetEmergencyThrottle(emergency_brake_throttle_0, emergency_brake_throttle_mode_0, driver_id_2);
    SetAllowEmergencyBrake(true);
    CalcControlValues();
    ASSERT_EQ(GetLongitudinalControl().deactivate_dbw, false);
}

TEST_F(TestMinimalArbitration, Lateral_control)
{
    // Testing:
    // - GetLateralControl

    //// Parameters

    std::string driver_id = "driver";

    aim::Traffic::EngageModeSettings engage_mode;
    engage_mode.LateralEnabled = true;

    Traffic::StandardCurvatureControlPositionOriantation standard_curvature;
    glm::dvec3 target_point = { 1.2, 2.3, 3.4 };
    glm::dvec3 target_rotation = { 4.5, 5.6, 7.8 };
    standard_curvature.target_point = target_point;
    standard_curvature.target_rotation = target_rotation;
    Traffic::CurvatureControl raw_curvature{ standard_curvature };

    float curvature = 8.9f;
    float steering_torque = 9.0f;
    float steering = 0.1f;

    //// Default

    ASSERT_EQ(GetLateralControl().mode == LateralControlMode::None, true);
    ASSERT_EQ(GetLateralControl().value.has_value(), false);
    ASSERT_EQ(GetLateralControl().curvature.has_value(), false);

    //// ScenarioSteeringWheelAngle

    SetSteeringAngle(steering, GetScenarioDriverID(), true);
    CalcControlValues();

    ASSERT_EQ(GetLateralControl().mode == LateralControlMode::SteeringWheelAngle, true);
    ASSERT_FLOAT_EQ(static_cast<float>(GetLateralControl().value.value()), steering);

    SetSteeringAngle(std::nullopt, GetScenarioDriverID(), false);

    //// ScenarioCurvature

    SetCurvature(raw_curvature, GetScenarioDriverID());
    CalcControlValues();

    ASSERT_EQ(std::holds_alternative<Traffic::StandardCurvatureControlPositionOriantation>(GetControlValues().m_raw_curvature.value()), true);
    const auto& typed_control = std::get<Traffic::StandardCurvatureControlPositionOriantation>(GetControlValues().m_raw_curvature.value());

    // volatile keyword is necessary here, clang may optimize these variables incorrectly, potentially causing the test to fail due to unexpected behavior
    volatile double target_point_x = typed_control.target_point.x;
    volatile double target_point_y = typed_control.target_point.y;
    volatile double target_point_z = typed_control.target_point.z;
    ASSERT_DOUBLE_EQ(target_point_x, target_point.x);
    ASSERT_DOUBLE_EQ(target_point_y, target_point.y);
    ASSERT_DOUBLE_EQ(target_point_z, target_point.z);

    ASSERT_DOUBLE_EQ(typed_control.target_rotation.x, target_rotation.x);
    ASSERT_DOUBLE_EQ(typed_control.target_rotation.y, target_rotation.y);
    ASSERT_DOUBLE_EQ(typed_control.target_rotation.z, target_rotation.z);

    //// DriverSteeringWheelTorque

    ASSERT_NO_THROW(SetEngageMode(engage_mode, driver_id));
    SetSteeringTorque(steering_torque, driver_id);
    CalcControlValues();

    ASSERT_EQ(GetLateralControl().mode == LateralControlMode::SteeringWheelTorque, true);
    ASSERT_FLOAT_EQ(static_cast<float>(GetLateralControl().value.value()), steering_torque);

    SetSteeringTorque(std::nullopt, driver_id);

    //// DriverCurvature

    SetCurvature(curvature, driver_id);
    CalcControlValues();

    ASSERT_EQ(GetLateralControl().mode == LateralControlMode::DriverCurvature, true);
    ASSERT_FLOAT_EQ(static_cast<float>(GetLateralControl().value.value()), curvature);

    SetCurvature(std::nullopt, driver_id);

    //// DriverSteeringWheelAngle

    SetSteeringAngle(steering, driver_id, true);
    CalcControlValues();

    ASSERT_EQ(GetLateralControl().mode == LateralControlMode::SteeringWheelAngle, true);
    ASSERT_FLOAT_EQ(static_cast<float>(GetLateralControl().value.value()), steering);
}

TEST_F(TestMinimalArbitration, Longitudinal_control)
{
    // Testing:
    // - GetLongitudinalControl
    // - SetAllowOverrideVehicleDynamics
    // - GetAllowOverrideVehicleDynamics

    //// Parameters

    std::string driver_id = "driver";

    aim::Traffic::EngageModeSettings engage_mode_0;
    engage_mode_0.LongitudinalEnabled = true;
    engage_mode_0.LongitudinalMods.UseAccelDecel = true;

    aim::Traffic::EngageModeSettings engage_mode_1;
    engage_mode_1.LongitudinalEnabled = true;
    engage_mode_1.LongitudinalMods.UseEmergencyBrake = true;

    float acceleration = 3.4f;
    float acceleration_gradient = 4.5f;
    float throttle = 5.6f;
    utils::AccelerationUnit throttle_mode = utils::AccelerationUnit::Original;
    float emergency_brake_throttle = -67.8f;
    utils::AccelerationUnit emergency_brake_throttle_mode = utils::AccelerationUnit::Original;

    //// Default

    ASSERT_EQ(GetLongitudinalControl().mode == LongitudinalControlMode::None, true);
    ASSERT_EQ(GetLongitudinalControl().value.has_value(), false);
    ASSERT_EQ(GetLongitudinalControl().unit.has_value(), false);
    ASSERT_EQ(GetLongitudinalControl().gradient.has_value(), false);

    //// ScenarioAccelerationOverride

    SetAcceleration(acceleration, std::nullopt, GetScenarioDriverID());
    SetAllowOverrideVehicleDynamics(true);
    CalcControlValues();

    ASSERT_EQ(GetLongitudinalControl().mode == LongitudinalControlMode::ScenarioAccelerationOverride, true);
    ASSERT_FLOAT_EQ(static_cast<float>(GetLongitudinalControl().value.value()), acceleration);

    SetAcceleration(std::nullopt, std::nullopt, GetScenarioDriverID());
    SetAllowOverrideVehicleDynamics(false);

    //// ScenarioThrottle

    SetThrottle(throttle, throttle_mode, GetScenarioDriverID());
    CalcControlValues();

    ASSERT_EQ(GetLongitudinalControl().mode == LongitudinalControlMode::ScenarioThrottle, true);
    ASSERT_FLOAT_EQ(static_cast<float>(GetLongitudinalControl().value.value()), throttle);

    SetThrottle(std::nullopt, std::nullopt, GetScenarioDriverID());

    //// ScenarioAcceleration

    // No gradient
    SetAcceleration(acceleration, std::nullopt, GetScenarioDriverID());
    CalcControlValues();

    ASSERT_EQ(GetLongitudinalControl().mode == LongitudinalControlMode::ScenarioAcceleration, true);
    ASSERT_FLOAT_EQ(static_cast<float>(GetLongitudinalControl().value.value()), acceleration);
    ASSERT_EQ(GetLongitudinalControl().gradient.has_value(), false);

    // With gradient
    SetAcceleration(acceleration, acceleration_gradient, GetScenarioDriverID());
    CalcControlValues();

    ASSERT_EQ(GetLongitudinalControl().mode == LongitudinalControlMode::ScenarioAcceleration, true);
    ASSERT_FLOAT_EQ(static_cast<float>(GetLongitudinalControl().value.value()), acceleration);
    ASSERT_FLOAT_EQ(static_cast<float>(GetLongitudinalControl().gradient.value()), acceleration_gradient);

    SetAcceleration(std::nullopt, std::nullopt, GetScenarioDriverID());

    //// DriverEmergencyBreakThrottle

    ASSERT_NO_THROW(SetEngageMode(engage_mode_1, driver_id));

    SetEmergencyThrottle(emergency_brake_throttle, emergency_brake_throttle_mode, driver_id);
    SetAllowEmergencyBrake(true);
    CalcControlValues();

    ASSERT_EQ(GetLongitudinalControl().mode == LongitudinalControlMode::DriverEmergencyBreakThrottle, true);
    ASSERT_FLOAT_EQ(static_cast<float>(GetLongitudinalControl().value.value()), emergency_brake_throttle);
    ASSERT_EQ(GetLongitudinalControl().gradient.has_value(), false);

    SetEmergencyThrottle(0.0f, emergency_brake_throttle_mode, driver_id);
    SetAllowEmergencyBrake(false);

    //// DriverThrottle

    ASSERT_NO_THROW(SetEngageMode(engage_mode_0, driver_id));
    SetThrottle(throttle, throttle_mode, driver_id);
    CalcControlValues();

    ASSERT_EQ(GetLongitudinalControl().mode == LongitudinalControlMode::DriverThrottle, true);
    ASSERT_FLOAT_EQ(static_cast<float>(GetLongitudinalControl().value.value()), throttle);
    ASSERT_EQ(GetLongitudinalControl().gradient.has_value(), false);
}
}
