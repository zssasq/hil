#pragma once

#ifdef LOG
#include <iostream>
namespace {
constexpr std::ostream& get_stream(std::string_view level) {
    return level == "ERROR" ? std::cerr : std::cout;
}

}  // namespace
#define HIL_LOG(level) get_stream(#level) << ("[" #level "]")

// __FILE__, __LINE__
// INFO = GLOG_INFO, WARNING = GLOG_WARNING, ERROR = GLOG_ERROR, FATAL =
// GLOG_FATAL;

#define HIL_LINFO(tag) HIL_LOG(INFO) << ("[" #tag "]")
#define HIL_LWARN(tag) HIL_LOG(WARNING) << ("[" #tag "]")
#define HIL_LERROR(tag) HIL_LOG(ERROR) << ("[" #tag "]")
#define HIL_LFATAL(tag) HIL_LOG(FATAL) << ("[" #tag "]")

// print message in compile
#pragma message "Log defined by SIM sdk"

#else

#include <glog/logging.h>
#define HIL_LOG(level) LOG(level)
#define HIL_LINFO(tag) HIL_LOG(INFO) << ("[" #tag "]")
#define HIL_LWARN(tag) HIL_LOG(WARNING) << ("[" #tag "]")
#define HIL_LERROR(tag) HIL_LOG(ERROR) << ("[" #tag "]")
#define HIL_LFATAL(tag) HIL_LOG(FATAL) << ("[" #tag "]")

// #pragma message "Log defined by glog"

#endif

namespace hil {
namespace common {

void InitLogging(const char*, bool init = false);

}  // namespace common
}  // namespace hil
