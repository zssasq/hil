#pragma once

#include "components/timer_component.h"

#include <chrono>
#include <aimotive/simulator/sensors/camera/interface/camera_sensor_messages.h>
#include "messages/cheryos/sensors/camera/image.pb.h"

#include "common/runtime_context.h"
#include "common/camera_encode.h"

namespace hil {
namespace components {

namespace assc = aim::sim::sensors::camera::interface;

using ZImage = zark::cheryos::Image;
using PubMsg = hobot::message::ProtoMsg<ZImage>;

struct CameraConfig : public TimerComponentConfig {};

class CameraComponent : public TimerComponent {
 public:
    CameraComponent(std::shared_ptr<hil::common::RuntimeContext> rt,
        const CameraConfig&                                      config)
        : TimerComponent(rt, config) {}

    virtual ~CameraComponent() {}

 protected:
    bool OnInit() override;

    bool OnTick(const uint64_t nano_ts) override;

    bool OnStart() override { return true; }

    bool OnStop() override { return true; }

 private:
    std::vector<common::Publisher<ZImage>::Ptr>         pubs_;
    std::vector<std::shared_ptr<common::CameraEncoder>> encoders_;
    std::vector<std::string>                            buffer_;
    std::shared_ptr<PubMsg>                             empty_fish_msg_;
    std::vector<uint64_t>                               frame_ids_;

    std::shared_ptr<PubMsg> BuildEmptyCameraMsg(int i, int w, int h);
    void                    ProcessFishCamera(int i, uint64_t time_ns);

    void ProcessCamera(
        const int i, const std::shared_ptr<assc::ColorImageMessage> image);
};

}  // namespace components
}  // namespace hil
