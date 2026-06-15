#pragma once

#include <string>
#include <functional>
#include <memory>
#include <atomic>
#include <mutex>
#include <unordered_map>
#include <vector>

#include "common/base_subscriber.h"
#include "common/base_publisher.h"

namespace hil {
namespace common {

class RuntimeContext {
 public:
    RuntimeContext() = default;

    virtual ~RuntimeContext() {}

    template <typename MsgType>
    std::shared_ptr<Subscriber<MsgType>> CreateSubscriber(
        const std::string& topic, const CallbackFunc<MsgType>& callback) {
        auto subscribe = std::make_shared<Subscriber<MsgType>>(topic, callback);
        subscribers_.emplace(topic, subscribe);
        return subscribe;
    }

    template <typename MsgType>
    std::shared_ptr<Publisher<MsgType>> CreatePublisher(
        const std::string& topic) {
        return std::make_shared<Publisher<MsgType>>(topic);
    }

 protected:
    std::unordered_multimap<std::string, SubscriberBase::Ptr> subscribers_;
};

}  // namespace common
}  // namespace hil