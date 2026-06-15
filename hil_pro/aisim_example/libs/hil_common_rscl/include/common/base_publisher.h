#pragma once

#include <ad_rscl/ad_rscl.h>

#include "common/logging.h"
#include "common/utils.h"

namespace hil {
namespace common {

template <typename T>
class Publisher {
    using PublisherType = senseAD::rscl::Publisher<T>;
    using ErrorCode     = std::error_code;

 public:
    using Ptr         = std::shared_ptr<Publisher<T>>;
    using MessageType = SendMsg<T>;

    explicit Publisher(const std::string& topic);

    std::shared_ptr<MessageType> NewMessage() {
        return publisher_->NewSendMsg();
    }

    ErrorCode Pub(const std::shared_ptr<MessageType>& msg) const {
        auto ret_code = publisher_->Publish(msg);
        return ret_code;
    }

 private:
    std::shared_ptr<PublisherType>             publisher_;
    std::unique_ptr<senseAD::rscl::comm::Node> node_;
};

template <typename T>
Publisher<T>::Publisher(const std::string& topic) {
    auto rt    = senseAD::rscl::GetCurRuntime();
    node_      = rt->CreateNode("hil_sim" + topic);
    publisher_ = node_->CreatePublisher<T>(topic);
}

}  // namespace common
}  // namespace hil
