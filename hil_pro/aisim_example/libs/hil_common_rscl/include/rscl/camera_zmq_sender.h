#pragma once

#include <memory>

#include "rscl/base_sender.h"
#include "data_type/driver_config.h"
#include "data_type/driver_interface.h"

namespace zmq {
class context_t;
class socket_t;

}  // namespace zmq

namespace hil {
namespace common {

class CameraZMQSender : public BaseSender {
 public:
    CameraZMQSender(const CameraZMQSender&) = delete;
    explicit CameraZMQSender(const std::any&);

    CameraZMQSender() = default;

    adStatus_t Send(const RawData& data) override final;
    adStatus_t Send(const char* data, size_t size) override final;
    adStatus_t Send(const std::shared_ptr<RawData>& data);

 private:
    bool     is_init_time_offset_;
    uint64_t offset_ns_;

    ZMQDriverConfig config_;

    std::shared_ptr<zmq::context_t> zmq_context_;
    std::shared_ptr<zmq::socket_t>  zmq_pub_socket_;
    // std::shared_ptr<zmq::socket_t> zmq_sub_socket_;
};

}  // namespace common

}  // namespace hil
