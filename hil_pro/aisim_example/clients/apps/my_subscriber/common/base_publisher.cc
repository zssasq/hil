#include "common/base_publisher.h"

namespace hil {
namespace common {

CommunicationInitializer communication_init_g;

CommunicationInitializer::CommunicationInitializer() {
    auto ret_code = hobot::communication::Init(
        hil::common::GetCurrentDir() + "/data/chery_config/communication.json");

    if (ret_code != hobot::communication::COMM_CODE_OK) {
        LOG(ERROR) << "Init tros communication failed: " << ErrorMsg(ret_code);
    } else {
        LOG(INFO) << "Init tros communication sucessful";
    }
}

}  // namespace common
}  // namespace hil