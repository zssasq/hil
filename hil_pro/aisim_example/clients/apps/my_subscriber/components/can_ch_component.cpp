#include "components/can_ch_component.h"

namespace hil {
namespace components {

float GetWheelDirection(float speed) {
    if (speed > 0.01) {
        return 1;
    } else if (speed < -0.01) {
        return 3;
    }
    return 4;
}

bool CHCANComponent::OnTick(uint64_t nano_ts) {
    // can_read(can_data,&mtx_can_read);
    // LOG << "on tick chcan component" ;
    if (vehicle_data_) {
        can_data->messages_tx[306].signals["SAM_1_SteeringAngle"].value =
            vehicle_data_->m_vehicle_state.m_steer_angle_rad *
            57.2958;  // (rad*) deg
        can_data->messages_tx[306].signals["SAM_1_SteeringAngleSpeed"].value =
            vehicle_data_->m_vehicle_state.m_steer_angle_rate *
            57.2958;  // (rad/s*) deg/s
        can_data->messages_tx[56].signals["VCU_ActualGear"].value =
            (int)vehicle_data_->m_vehicle_state.m_gear + 1;  // 默认D档4: Gear D
        can_data->messages_tx[1204].signals["VCU_AcceleratorPosRaw"].value =
            vehicle_data_->m_vehicle_state
                .m_accel_pedal_position;  // 真实油门踏板位置，只表示真实油门踏板的位置
        can_data->messages_tx[59].signals["VCU_GasPedalPosition"].value =
            vehicle_data_->m_vehicle_state.m_accel_pedal_position;

        can_data->messages_tx[152]
            .signals["ABS_ESP_1_VehicleSpeedVSOSig"]
            .value = vehicle_data_->m_vehicle_state.m_vehicle_speed_mps * 3.6;

        can_data->messages_tx[33]
            .signals["ACU_3_LongitudinalAcceleration"]
            .value =
            vehicle_data_->m_vehicle_state.m_longitudinal_acceleration_mpss /
            9.8;  // 车辆纵向加速度 g
        can_data->messages_tx[49].signals["ACU_2_LateralAcceleration"].value =
            vehicle_data_->m_vehicle_state.m_lateral_acceleration_mpss /
            9.8;  // 车辆横向加速度 g
        can_data->messages_tx[49].signals["ACU_2_YawRate"].value =
            vehicle_data_->m_vehicle_state.m_yaw_rate_rps * 57.2958;  // deg/sec

        assert(vehicle_data_->m_vehicle_state.m_wheels.size() == 4);
        auto& wheels = vehicle_data_->m_vehicle_state.m_wheels;
        can_data->messages_tx[587].signals["LHFWheelSpeedRaw"].value =
            wheels[0].m_linear_speed;
        can_data->messages_tx[587].signals["RHFWheelSpeedRaw"].value =
            wheels[1].m_linear_speed;
        can_data->messages_tx[587].signals["LHRWheelSpeedRaw"].value =
            wheels[2].m_linear_speed;
        can_data->messages_tx[587].signals["RHRWheelSpeedRaw"].value =
            wheels[3].m_linear_speed;

        can_data->messages_tx[587].signals["LHFWheelDriveDirection"].value =
            GetWheelDirection(wheels[0].m_linear_speed);
        can_data->messages_tx[587].signals["RHFWheelDriveDirection"].value =
            GetWheelDirection(wheels[1].m_linear_speed);
        can_data->messages_tx[587].signals["LHRWheelDriveDirection"].value =
            GetWheelDirection(wheels[2].m_linear_speed);
        can_data->messages_tx[587].signals["RHRWheelDriveDirection"].value =
            GetWheelDirection(wheels[3].m_linear_speed);

        can_write(can_data, nano_ts, &mtx_can_write, true);
    }
    return true;
}

void CHCANComponent::can_init_data(std::shared_ptr<CanData>& can_data) {
    // LOG << "[chcan] init data implementation" ;
    can_data->hnd_db        = NULL;
    can_data->channel       = 0;
    can_data->cntr          = 0;
    can_data->dbc_file_name = "CH.dbc";
    can_data->counter_list  = {
        {10, 0},
        {20, 0},
        {100, 0},
    };
    can_data->messages_tx = {// CH Can tx
        {306, {NULL, "SAS_1", 10, 8,
                  {
                      // 0x132
                      {"SAM_1_RollgCntr", {NULL, 0}},  // ROLLING COUNTER
                      {"SAM_1_SteeringAngle",
                          {NULL, 0.0}},  // Carla 方向盘转角 deg
                      {"SAM_1_SteeringAngleVD", {NULL, 0}},  // 默认有效0: Valid
                      {"SAM_1_SteeringAngleSpeed",
                          {NULL, 0}},  // Carla 方向盘转速 deg/Sec
                      {"SAM_1_SteeringAngleSpeedVD",
                          {NULL, 0}},  // 默认有效0: Valid
                  }}},
        {555, {NULL, "ONEBOX_3", 20, 48,
                  {
                      // 0x22B
                      {"ONEBOX_3_RollgCntr1", {NULL, 0}},  // ROLLING COUNTER
                      {"ONEBOX_3_RollgCntr2", {NULL, 0}},  // ROLLING COUNTER
                      {"ONEBOX_3_RollgCntr3", {NULL, 0}},  // ROLLING COUNTER
                      {"ONEBOX_3_RollgCntr4", {NULL, 0}},  // ROLLING COUNTER
                      {"AVHSts", {NULL, 0}},               // 逻辑赋值
                      {"VehicleStandstill", {NULL, 0}},    // 逻辑赋值
                      {"CDDActive", {NULL, 1}},     // 默认激活1: Active
                      {"CDDAvailable", {NULL, 1}},  // 默认有效1: Available
                      {"SCMActive", {NULL, 1}},     // 默认激活1: Active
                      {"SCMAvalable", {NULL, 1}},   // 默认有效1: Available
                      {"DTC_Intervention", {NULL, 0}},  // 默认0:No active
                      {"DTCAvailable", {NULL, 1}},  // 默认有效1: Available
                      {"DTCActive", {NULL, 0}},     // 默认0: Not active
                      {"NoBrakeForce", {NULL, 1}},  // 逻辑赋值
                      {"IPB_PlungerPressure", {NULL, 0}},  // 逻辑赋值
                      {"IPB_PlungerPressureValidData",
                          {NULL, 0}},  // 默认有效0: Valid
                      {"IPB_InputRodStroke", {NULL, -5.0}},  // 逻辑赋值
                      {"IPB_InputRodStrokeStatus",
                          {NULL, 0}},  // 默认有效0: Valid
                  }}},
        {56,
            {NULL, "VCU_COM_10", 10, 16,
                {
                    // 0X038
                    {"VCU_10_RollgCntr", {NULL, 0}},   // ROLLING COUNTER
                    {"VCU_BrakePedalSts", {NULL, 0}},  // 默认值0: Released
                    {"VCU_BrakePedalStsValidData",
                        {NULL, 0}},                 // 默认有效0: Valid
                    {"VCU_ActualGear", {NULL, 0}},  // 默认D档4: Gear D
                    {"VCU_ActualGearValidData", {NULL, 0}},  // 默认有效0: Valid
                }}},
        {152,
            {NULL, "ONEBOX_1", 10, 24,
                {
                    // 0X098
                    {"ONEBOX_1_RollgCntr1", {NULL, 0}},    // ROLLING COUNTER
                    {"ONEBOX_1_RollgCntr2", {NULL, 0}},    // ROLLING COUNTER
                    {"IPB_SimulatorPressure", {NULL, 0}},  // 逻辑赋值
                    {"IPB_SimulatorPressureStatus",
                        {NULL, 0}},                      // 默认有效0: Valid
                    {"ABS_ESP_1_ABSActive", {NULL, 0}},  // 默认值0: Not active
                    {"ABS_ESP_1_VDCActive", {NULL, 0}},  // 默认值0: Not active
                    {"ABS_ESP_1_VDCFailSts",
                        {NULL, 0}},  // 默认值0: Not present
                    {"ABS_ESP_1_TCSActive", {NULL, 0}},  // 默认值0: Not active
                    {"ABS_ESP_1_TCSFailSts",
                        {NULL, 0}},  // 默认值0: Not present
                    {"ABS_ESP_1_HHCFailSts",
                        {NULL, 0}},            // 默认值0: Not present
                    {"HHCActive", {NULL, 0}},  // 默认值 0: Not active
                    {"ABS_ESP_1_HDCCtrlSts", {NULL, 0}},  // 默认值0: Off
                    {"ABS_ESP_1_HDCFailSts",
                        {NULL, 0}},  // 默认值0: Not present
                    {"ABS_ESP_1_ESPSwitchStatus", {NULL, 0}},  // 默认值0: On
                    {"SwitchOffCruiseControl",
                        {NULL, 0}},  // 默认值0: Not switch off cruise control
                    {"AEBdecActive", {NULL, 0}},     // 逻辑赋值
                    {"AEBdecAvailable", {NULL, 1}},  // 默认有效1: Available
                    {"CDPActive", {NULL, 0}},  // 默认值：0: Not active未激活
                    {"CDPFailSts", {NULL, 0}},  // 默认值0: Not present
                    {"ABS_ESP_1_VehicleSpeedVSOSig", {NULL, 0}},  // 车速 (km/h)
                    {"ESP1_VehicleSpeedVSOSigValidData",
                        {NULL, 0}},  // 默认有效0: Valid
                    {"ABS_ESP_1_EBDFailSts",
                        {NULL, 0}},  // 默认值0：Not present
                    {"ABS_ESP_1_ABSFailSts",
                        {NULL, 0}},  // 默认值0：Not present
                }}},
        {1204,
            {NULL, "VCU_1_G", 100, 8,
                {
                    // 0X4B4
                    {"VCU_1_G_RollgCntr", {NULL, 0}},  // ROLLING COUNTER
                    {"VCU_AcceleratorPosRaw",
                        {NULL,
                            0}},  // 真实油门踏板位置，只表示真实油门踏板的位置
                    {"VCU_DriveMode", {NULL, 2}},  // 默认2: Normal
                }}},
        {59, {NULL, "VCU_ONEBOX_11", 10, 64,
                 {
                     // 0X03B
                     {"VCU_11_RollgCntr1", {NULL, 0}},  // ROLLING COUNTER
                     {"VCU_11_RollgCntr2", {NULL, 0}},  // ROLLING COUNTER
                     {"VCU_11_RollgCntr3", {NULL, 0}},  // ROLLING COUNTER
                     {"VCU_11_RollgCntr4", {NULL, 0}},  // ROLLING COUNTER
                     {"VCU_AcceleratorPosRawIVD",
                         {NULL, 0}},  // 默认有效0: Valid
                     {"VCU_GasPedalPosition", {NULL, 0}},  // unit: %
                     {"VCU_GasPedalPositionInvalidData",
                         {NULL, 0}},  // 默认有效0: Valid
                 }}},
        {75, {NULL, "VCU_ADCC_12", 10, 24,
                 {
                     // 0X04B
                     {"VCU_12_RollgCntr1", {NULL, 0}},  // ROLLING COUNTER
                     {"VCU_12_RollgCntr2", {NULL, 0}},  // ROLLING COUNTER
                     {"VCU_12_RollgCntr3", {NULL, 0}},  // ROLLING COUNTER
                     {"VCU_12_DrvrAccrPedlOvrd",
                         {NULL, 0}},  // 默认值0: Not override
                 }}},
        {33, {NULL, "ACU_3", 10, 8,
                 {
                     // 0X021
                     {"ACU_3_RollgCntr1", {NULL, 0}},  // ROLLING COUNTER
                     {"ACU_3_LongitudinalAcceleration",
                         {NULL, 0}},  // 车辆纵向加速度 g
                     {"ACU_3_LongitudinalAccelerationVD",
                         {NULL, 0}},  // 默认值0: Valid
                 }}},
        {49,
            {NULL, "ACU_2", 10, 8,
                {
                    // 0X031
                    {"ACU_2_RollgCntr1", {NULL, 0}},  // ROLLING COUNTER
                    {"ACU_2_LateralAcceleration",
                        {NULL, 0}},  // 车辆横向加速度 g
                    {"ACU_2_LateralAccelerationSigVD",
                        {NULL, 0}},                // 默认值0: Valid
                    {"ACU_2_YawRate", {NULL, 0}},  // 车辆横摆角速度 deg/sec
                    {"ACU_2_YawrateSigValidData", {NULL, 0}},  // 默认值0: Valid
                    {"ACU_2_YASCalibrationSts",
                        {NULL, 0}},  // 默认值1: Sensor calibrated
                }}},
        {587,
            {NULL, "ONEBOX_4", 20, 48,
                {
                    // 0X24B
                    {"ONEBOX_4_RollgCntr1", {NULL, 0}},  // ROLLING COUNTER
                    {"ONEBOX_4_RollgCntr2", {NULL, 0}},  // ROLLING COUNTER
                    {"ONEBOX_4_RollgCntr3", {NULL, 0}},  // ROLLING COUNTER
                    {"ONEBOX_4_RollgCntr4", {NULL, 0}},  // ROLLING COUNTER
                    {"LHFWheelSpeedRaw", {NULL, 0}},     // 左前轮轮速m/s
                    {"LHFWheelSpeedRawValidData", {NULL, 0}},  // 默认值0: Valid
                    {"RHFWheelSpeedRaw", {NULL, 0}},  // 右前轮轮速m/s
                    {"RHFWheelSpeedRawValidData", {NULL, 0}},  // 默认值0: Valid
                    {"LHRWheelSpeedRaw", {NULL, 0}},  // 左后轮轮速m/s
                    {"LHRWheelSpeedRawValidData", {NULL, 0}},  // 默认值0: Valid
                    {"RHRWheelSpeedRaw", {NULL, 0}},  // 右后轮轮速m/s
                    {"RHRWheelSpeedRawValidData", {NULL, 0}},  // 默认值0: Valid
                    {"LHFWheelDriveDirection", {NULL, 0}},  // 左前轮驱动方向
                    {"RHFWheelDriveDirection", {NULL, 0}},  // 右前轮驱动方向
                    {"LHRWheelDriveDirection", {NULL, 0}},  // 左后轮驱动方向
                    {"RHRWheelDriveDirection", {NULL, 0}},  // 右后轮驱动方向
                }}},
        {335,
            {NULL, "ONEBOX_5", 10, 24,
                {
                    // 0X14F
                    {"ONEBOX_5_RollgCntr1", {NULL, 0}},  // ROLLING COUNTER
                    {"ONEBOX_5_PilotParkBrkDecActSts", {NULL, 0}},  // 逻辑赋值
                    {"ONEBOX_5_SysBrkP",
                        {NULL,
                            0}},  // 驾驶员踏板压力：先给默认值0，若需模拟驾驶员干预在做逻辑赋值
                    {"ONEBOX_5_SysBrkPVld", {NULL, 1}},  // 默认值1: Available
                    {"ONEBOX_5_AbpActSts", {NULL, 0}},   // 逻辑赋值
                    {"ONEBOX_5_AbpAvlSts", {NULL, 1}},  // 默认值1: Available
                    {"ONEBOX_5_AwbActSts", {NULL, 0}},  // 逻辑赋值
                    {"ONEBOX_5_AwbAvlSts", {NULL, 1}},  // 默认值1: Available
                    {"ONEBOX_5_AbaActSts", {NULL, 0}},  // 逻辑赋值
                    {"ONEBOX_5_AbaAvlSts", {NULL, 1}},  // 默认值1: Available
                    {"ONEBOX_5_AbaLvlSts", {NULL, 0}},  // 逻辑赋值
                }}},
        {290, {NULL, "EPS_1", 10, 8,
                  {
                      // 0X122
                      {"EPS_1_RollgCntr", {NULL, 0}},  // ROLLING COUNTER
                      {"EPSFailSts", {NULL, 0}},  // 默认值0: Not present
                  }}},
        {421, {NULL, "EPS_4", 10, 48,
                  {
                      // 0X1A5
                      {"EPS_4_RollgCntr1", {NULL, 0}},  // ROLLING COUNTER
                      {"EPS_4_RollgCntr2", {NULL, 0}},  // ROLLING COUNTER
                      {"EPS_4_RollgCntr3", {NULL, 0}},  // ROLLING COUNTER
                      {"EPS_4_RollgCntr4", {NULL, 0}},  // ROLLING COUNTER
                      {"EPS_4_RollgCntr5", {NULL, 0}},  // ROLLING COUNTER
                      {"EPS_4_SteerMod", {NULL, 2}},  // 默认值2: Driving mode
                  }}}};
    can_data->messages_rx = {};  // CH Can rx
    // LOG << "[chcan] init data implementation done" ;
    // LOG << can_data->channel ;
    // LOG << can_data->dbc_file_name ;
    // LOG << can_data->messages_tx[306].period ;
    // LOG << can_data->messages_tx[555].length ;
    // LOG << can_data->messages_tx[587].hnd_db_msg ;
    // std::this_thread::sleep_for(std::chrono::seconds(10));
}

}  // namespace components
}  // namespace hil
