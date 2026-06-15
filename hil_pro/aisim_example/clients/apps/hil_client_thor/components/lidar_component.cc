#include "components/lidar_component.h"
#include <glog/logging.h>
#include <ostream>
#include <unordered_map>

namespace hil {
namespace components {

bool LidarComponent::OnInit() {
    LidarClientConfig config;
    config.ip         = "172.16.30.42";
    config.port       = 50000;
    config.param_file = "data/extra_config/lidar_params.csv";
    m_lidar_client    = std::make_unique<LidarClient>(config);
    m_lidar_client->Start();

    context_->CreateSubscriber<LidarMessage>(
        "/lidar_sensor/front_lidar", [this](std::shared_ptr<LidarMessage> msg) {
            m_lidar_client->Push(msg);
        });

    LOG(INFO) << "Lidar component initialized successfully.";
    return true;
}

bool LidarComponent::OnTick(uint64_t nano_ts) { return true; }

}  // namespace components
}  // namespace hil
