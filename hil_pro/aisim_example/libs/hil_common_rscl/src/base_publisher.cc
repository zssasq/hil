#include "common/base_publisher.h"

namespace hil {
namespace common {

// void CommunicationInitializer() {
//     static bool initailized = false;
//     if (!initailized) {
//         auto ret_code = hobot::communication::Init(
//             "/opt/aiMotive/toolchains/data/chery_config/communication.json");
//         if (ret_code != hobot::communication::COMM_CODE_OK) {
//             LOG(ERROR) << "Init tros communication failed: "
//                        << ErrorMsg(ret_code);
//         } else {
//             LOG(INFO) << "Init tros communication sucessful";
//         }
//         std::cout << "Init tros communication " << ret_code << std::endl;
//     }
//     initailized = true;
// }

}  // namespace common
}  // namespace hil