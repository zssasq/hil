#include "components/can_da_component.h"

namespace hil {
namespace components {

bool DACANComponent::OnTick(uint64_t nano_ts) {
    can_write(can_data, nano_ts, &mtx_can_write, true);
    return true;
}

bool DACANComponent::OnStart() {
    if (!m_can_thead_running.exchange(true)) {
        m_can_thread = std::make_unique<std::thread>(
            &DACANComponent::receive_can_msg_worker, this);
    }

    return true;
}

bool DACANComponent::OnStop() {
    if (m_can_thread && m_can_thread->joinable()) {
        m_can_thead_running.store(false);
        m_can_thread->join();
        m_can_thread.reset();
    }

    return true;
}

void DACANComponent::can_init_data(std::shared_ptr<CanData>& can_data) {
    can_data->hnd_db        = NULL;
    can_data->channel       = 1;
    can_data->cntr          = 0;
    can_data->dbc_file_name = "DA.dbc";
    can_data->counter_list  = {
        {10, 0},
        {20, 0},
        {100, 0},
    };
    can_data->messages_tx = {
        // DA Can tx
        {571,
            {NULL, "FLZCU_1", 20, 8,
                {
                    // 0X23B
                    {"FLZCU_1_RollgCntr", {NULL, 0}},  // ROLLING COUNTER
                    {"LHTurnlightSts", {NULL, 0}},     // 默认值0: Not active
                    {"RHTurnlightSts", {NULL, 0}},     // 默认值0: Not active
                    {"FL_SeatOccupiedSts", {NULL, 1}},  // 默认值1: Active
                    {"HoodSts", {NULL, 0}},             // 默认值0: Close
                    {"LHFdoorSts", {NULL, 0}},          // 默认值0: Close
                    // {"LHTurnSW", {NULL, 0}}, // 默认值0: Off
                    // {"RHTurnSW", {NULL, 0}}, // 默认值0: Off
                    {"LHFSeatBeltSW", {NULL, 1}},  // 默认值1: Active
                    // {"DirectionIndLeft", {NULL, 0}}, // 默认值0: Close
                    // {"DirectionIndRight", {NULL, 0}}, // 默认值0: Close
                    {"FL_SeatBeltFaultStatus", {NULL, 0}},  // 默认值0: No fault
                    // FLZCU_1_Resd,HoodLockSts, LHFDoorLockSts
                }}},
        {603, {NULL, "FLZCU_2", 100, 8,
                  {
                      // 0X25B
                      {"FLZCU_2_RollgCntr", {NULL, 0}},  // ROLLING COUNTER
                      {"FLZCU_2_PowerMode", {NULL, 2}},  // 默认值2: On
                  }}},
        {1030, {NULL, "FLZCU_12", 100, 16,
                   {
                       // 0X406
                       {"FLZCU_12_RollgCntr", {NULL, 0}},  // ROLLING COUNTER
                       {"FLZCU_FrontWiperWipingStatus",
                           {NULL, 0}},  // 默认值0: Off
                   }}},
        {699, {NULL, "RZCU_2", 20, 8,
                  {
                      // 0X2BB
                      {"RZCU_2_RollgCntr", {NULL, 0}},  // ROLLING COUNTER
                      {"LHRdoorSts", {NULL, 0}},        // 默认值0: Close
                  }}},
        {683, {NULL, "FRZCU_1", 20, 8,
                  {
                      // 0X2AB
                      {"FRZCU_1_RollgCntr", {NULL, 0}},  // ROLLING COUNTER
                      // {"FRZCU_1_Resd", {NULL, 0}}, // >>> 补充
                      {"RHFDoorSts", {NULL, 0}},  // 默认值0: Close
                      {"RHRDoorSts", {NULL, 0}},  // 默认值0: Close
                      // {"RHFDoorLockSts", {NULL, 0}}, // >>> 补充
                      // {"RHRDoorLockSts", {NULL, 0}}, // >>> 补充
                  }}},
    };
    can_data->messages_rx = {
        // DA Can rx
        {325, {NULL, "ADS_ONEBOX_2", 10, 24,
                  {
                      // 0X145
                      {"FCM_2_Avl", {NULL, 0}},
                      {"FCM_2_AebReqTyp", {NULL, 0}},
                      {"FCM_2_AebTarDec", {NULL, 0}},
                      {"FCM_2_AebTarDecVld", {NULL, 0}},
                      {"FCM_2_AwbReq", {NULL, 0}},
                      {"FCM_2_AwbLvl", {NULL, 0}},
                      {"FCM_2_BrkPreFillReq", {NULL, 0}},
                      {"FCM_2_AbaReq", {NULL, 0}},
                      {"FCM_2_AbaLvl", {NULL, 0}},
                  }}},
        {788, {NULL, "ADS_COM_2", 50, 8,
                  {
                      // 0X314
                      {"ADS_2_AEBStatus", {NULL, 0}},
                      {"ADS_2_FCWStatus", {NULL, 0}},
                  }}},
    };
}

void DACANComponent::receive_can_msg_worker() {
    while (m_can_thead_running.load()) {
        can_read(can_data, &mtx_can_read);
    }
}

}  // namespace components
}  // namespace hil
