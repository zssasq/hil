#include "rscl/base_sender.h"

#include "common/logging.h"

namespace hil {
namespace common {

BaseSender::~BaseSender() { LOG(INFO) << "Send closed"; }

std::vector<std::string> BaseSender::GetRecvIPs() const {
    char* ip;
    ip = getenv("DAEMON_slave_ip");
    if (ip == nullptr) {
        LOG(INFO) << "not set recv_ip env param, use default \" 0.0.0.0 \"";
        return {"0.0.0.0"};
    } else {
        std::string              s(ip);
        std::string              delimiter = ",";
        std::vector<std::string> ips;
        while (true) {
            auto pos = s.find(delimiter);
            if (pos == std::string::npos) {
                break;
            }
            auto ip = s.substr(0, pos);
            ips.emplace_back(ip);
            s.erase(0, pos + delimiter.length());
        }
        if (!s.empty()) {
            ips.emplace_back(s);
        }
        return ips;
    }
}

}  // namespace common

}  // namespace hil
