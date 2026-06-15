#include "common/logging.h"

#include <unordered_map>

#include "common/logging.h"

namespace {

const static std::unordered_map<std::string, int> k_level_map = {
    {"trace", google::INFO}, {"debug", google::INFO}, {"info", google::INFO},
    {"warn", google::WARNING}, {"error", google::ERROR},
    {"critical", google::FATAL}, {"off", google::NUM_SEVERITIES}};
}

namespace hil {
namespace common {

void InitLogging(const char* argv0, bool init) {
    if (init) {
        google::InitGoogleLogging(argv0);
        // google::SetLogDestination(google::INFO,
        //     "/tmp/aim_log.log");  // 设置INFO级别日志输出到 my_log.log
        // google::SetLogDestination(google::WARNING,
        //     "/tmp/aim_log.log");  // 设置WARNING级别日志输出到 my_log.log
        // google::SetLogDestination(google::ERROR,
        //     "/tmp/aim_log.log");  // 设置ERROR级别日志输出到 my_log.log
        // google::SetLogDestination(google::FATAL,
        //     "/tmp/aim_log.log");  // 设置FATAL级别日志输出到 my_log.log
    }

    const char* env_log_level = std::getenv("LOG_level");
    if (env_log_level) {
        FLAGS_minloglevel = k_level_map.at(std::string(env_log_level));
    }
    const char* env_log_tostderr = std::getenv("LOG_tostderr");
    if (env_log_tostderr) {
        FLAGS_logtostderr = std::stoi(env_log_tostderr);
    }
}

}  // namespace common
}  // namespace hil
