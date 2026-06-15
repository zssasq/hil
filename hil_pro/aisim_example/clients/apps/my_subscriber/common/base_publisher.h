#pragma once

#include <communication/publisher.h>
#include <message/proto/proto_msg.hpp>
#include <message/proto/proto_serializer.hpp>
#include <glog/logging.h>

#include "common/utils.h"
#include "common/conf_reader.h"

namespace hil {
namespace common {

using ErrorCode = hobot::communication::ErrorCode;

class CommunicationInitializer {
 public:
    CommunicationInitializer();
};

template <typename T>
class Publisher {
 public:
    using Ptr                = std::shared_ptr<Publisher<T>>;
    using MessageType        = hobot::message::ProtoMsg<T>;
    using MessageTypeSupport = hobot::message::ProtobufSerializer<T>;

    explicit Publisher(const std::string& topic);

    std::shared_ptr<MessageType> NewMessage() {
        return std::make_shared<MessageType>();
    }

    ErrorCode Pub(const std::shared_ptr<MessageType>& msg) const {
        auto ret_code = publisher_->Pub(msg);
        return ret_code;
    }

 private:
    std::shared_ptr<hobot::communication::Publisher<MessageTypeSupport>>
        publisher_;
};

template <typename T>
Publisher<T>::Publisher(const std::string& topic) {
    hobot::communication::CommAttr comm_attr;
    int                            protocol;

    GetCommunicationConf(topic, &comm_attr, &protocol);

    ErrorCode error_code;

    publisher_ = hobot::communication::Publisher<MessageTypeSupport>::New(
        comm_attr, topic, 0, static_cast<ProtocolType>(protocol), &error_code);
    if (!publisher_) {
        LOG(ERROR) << "Create publisher failed";
    }
}

}  // namespace common
}  // namespace hil
