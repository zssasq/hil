#include "components/timer_component.h"

#include <chrono>
#include <messages/cheryos/sensors/radar/front_radar.pb.h>
#include <messages/cheryos/sensors/radar/corner_radar.pb.h>
#include <aimotive/simulator/sensors/radar/interface/radar_messages.h>
#include <aimotive/simulator/sensors/radar/interface/radar_sensor_proxy.h>

#include "common/runtime_context.h"

namespace hil {
namespace components {

namespace assr = aim::sim::sensors::radar::interface;
namespace zc   = zark::cheryos;

struct RadarConfig : public TimerComponentConfig {};

class RadarComponent : public TimerComponent {
 public:
    RadarComponent(std::shared_ptr<hil::common::RuntimeContext> rt,
        const RadarConfig&                                      config)
        : TimerComponent(rt, config) {}

    virtual ~RadarComponent() {}

 protected:
    bool OnInit() override;

    bool OnTick(const uint64_t nano_ts) override;

    bool OnStart() override {
        LOG(INFO) << "Radar Component on Start";
        return true;
    }

    bool OnStop() override {
        LOG(INFO) << "Radar component on Stop";
        return true;
    }

 private:
    void ProcessFrontRadar(
        const common::Publisher<zc::FrontRadarMsg>::Ptr& publisher,

        const std::shared_ptr<assr::RadarMessage> msg,
        const uint64_t                            nano_ts);
    void ProcessCornerRader(
        const common::Publisher<zc::CornerRadarMsg>::Ptr& publisher,
        const std::shared_ptr<assr::RadarMessage>         msg,
        const uint64_t                                    nano_ts);

 private:
    std::shared_ptr<assr::RadarMessage>                    radar_f_data_;
    std::shared_ptr<assr::RadarMessage>                    radar_rl_data_;
    std::shared_ptr<assr::RadarMessage>                    radar_rr_data_;
    std::shared_ptr<common::Publisher<zc::FrontRadarMsg>>  publisher_f_;
    std::shared_ptr<common::Publisher<zc::CornerRadarMsg>> publisher_rl_;
    std::shared_ptr<common::Publisher<zc::CornerRadarMsg>> publisher_rr_;
    assr::Config                                           radar_config_info;
};

}  // namespace components
}  // namespace hil
