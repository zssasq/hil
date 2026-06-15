#include "common/base_subscriber.h"

namespace hil {
namespace common {

TransmitEval::TransmitEval() {}

TransmitEval::TransmitEval(TransmitEval&& other) noexcept {}

TransmitEval& TransmitEval::operator=(TransmitEval&& other) noexcept {
    return *this;
}

TransmitEval& TransmitEval::operator+=(const uint64_t byte_size) {
    return *this;
}

double TransmitEval::UpdateFrameRatio() { return 0; }

void TransmitEval::Reset() {}

SubscriberBase::SubscriberBase(const std::string& topic_name)
    : topic_name_(topic_name), transmit_eval_{} {}

}  // namespace common
}  // namespace hil
