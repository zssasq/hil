#pragma once

#include "common/runtime_context.h"

#include <unordered_map>

#include <aimotive/simulator/ego_vehicle/interface/ego_vehicle_proxy.h>
#include <aimotive/simulator/sensors/common/interface/i_sensor.h>

namespace hil {
namespace common {

namespace ass  = aim::sim::sensors;
namespace asei = aim::sim::ego_vehicle::interface;

class AiSimRuntimeContext : public RuntimeContext {
 public:
    explicit AiSimRuntimeContext(
        const std::unique_ptr<asei::EgoVehicleProxy>& ego);

    void IninSensors();

 private:
    const std::unique_ptr<asei::EgoVehicleProxy>& m_ego;

    using ProxyCreator =
        std::function<std::unique_ptr<ass::common::interface::ISensor>(
            asei::EgoVehicleProxy&,
            const asei::SensorDescription&,
            const std::unordered_multimap<std::string, SubscriberBase::Ptr>&)>;

    using ProxyCreatorFactory = std::function<ProxyCreator(void)>;

    std::unordered_map<std::string, ProxyCreatorFactory> proxy_factories_;

    std::vector<std::unique_ptr<ass::common::interface::ISensor>> sensors_;

    void InitProxyCreators();

    template <class ProxyType>
    void RegisterProxyCreator();
};

}  // namespace common

}  // namespace hil
