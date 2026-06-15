#ifndef CAN_BASE_COMPONENT_H
#define CAN_BASE_COMPONENT_H

#include "stdio.h"
#include "stdlib.h"
#include <cstring>
#include <string>
#include <vector>
#include <iostream>
#include <map>
#include <thread>
#include <mutex>
#include <chrono>
#include <atomic>
#include <variant>
#include <unordered_map>

#include <canlib.h>
#include "kvaDbLib.h"
#include <glog/logging.h>
#include "components/timer_component.h"

#include <aimotive/simulator/sensors/vehicle/interface/vehicle_messages.h>

#include "common/runtime_context.h"

namespace hil {
namespace components {

namespace assv = aim::sim::sensors::vehicle::interface;

extern unsigned char                                     crc8_lut[256];
extern std::unordered_map<std::string, std::vector<int>> DataID_dict;

struct Signal {
    KvaDbSignalHnd hnd_db_sig;
    float          value;
};

struct Message {
    KvaDbMessageHnd                         hnd_db_msg;
    std::string                             msgname;
    int                                     period;
    int                                     length;  // byte count
    std::unordered_map<std::string, Signal> signals;
};

struct CanData {
    KvaDbHnd                                       hnd_db;
    canHandle                                      hnd_can_read  = canOK;
    canHandle                                      hnd_can_write = canOK;
    int                                            channel;
    bool                                           isVirtual = false;
    int                                            cntr;
    std::string                                    dbc_file_name;
    std::unordered_map<unsigned int, unsigned int> counter_list;
    std::unordered_map<unsigned int, Message>      messages_tx;
    std::unordered_map<unsigned int, Message>      messages_rx;
};

struct CANConfig : public TimerComponentConfig {};

class CANComponent : public TimerComponent {
 public:
    CANComponent(std::shared_ptr<hil::common::RuntimeContext> rt,
        const CANConfig&                                      config)
        : TimerComponent(rt, config) {}

    virtual ~CANComponent() {
        canBusOff(can_data->hnd_can_read);
        canClose(can_data->hnd_can_read);
        canBusOff(can_data->hnd_can_write);
        canClose(can_data->hnd_can_write);
    }

    // CanData* getCanDataPtr() const {
    //     return can_data;
    // }
    std::shared_ptr<hil::components::CanData> getCanDataPtr() const {
        return std::shared_ptr<hil::components::CanData>(
            can_data);  // 使用裸指针来构造shared_ptr
    }

 protected:
    bool OnInit() override;

    bool OnTick(uint64_t nano_ts) override;

    virtual void can_init_data(std::shared_ptr<CanData>& can_data) = 0;

    void can_init_handles(std::shared_ptr<CanData>& can_data);

    void can_init(std::shared_ptr<CanData>& can_data);

    int can_read(std::shared_ptr<CanData>& candata, std::mutex* mtx_can_read);

    int can_write(std::shared_ptr<CanData>& candata,
        uint64_t                            nano_ts,
        std::mutex*                         mtx_can_write,
        bool                                can_write_active = true);

    // CanData* can_data;
    std::shared_ptr<CanData> can_data    = std::make_shared<CanData>();
    unsigned int             BASE_PERIOD = 10;
    // canHandle                 hnd_can_read = canOK;
    // canHandle                 hnd_can_write = canOK;
    std::mutex mtx_can_read;
    std::mutex mtx_can_write;
    // unsigned int BASE_COUNTER = 0;

    std::shared_ptr<assv::VehicleMessage> vehicle_data_;

 private:
    // std::shared_ptr<common::Publisher<zc::FrontRadarObjectArray>> publisher_;
};

}  // namespace components
}  // namespace hil

#endif  // CAN_BASE_COMPONENT_H
