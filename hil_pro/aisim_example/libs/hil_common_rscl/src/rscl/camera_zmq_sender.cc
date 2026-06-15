#include "rscl/camera_zmq_sender.h"

#include <cppzmq/zmq.hpp>

#include "data_type/camera_image.h"

#include "common/utils.h"
#include "common/logging.h"

namespace hil {
namespace common {
CameraZMQSender::CameraZMQSender(const std::any& interface)
    : zmq_context_(std::make_shared<zmq::context_t>(2)) {
    auto driver_interface = std::any_cast<DriverInterFace>(interface);
    auto config = std::any_cast<SocketDriverParam>(driver_interface.param);
    this->Topic(driver_interface.sensor_name);

    if (config.port == 0) {
        auto ips     = this->GetRecvIPs();
        config_.ip   = ips[0];
        config_.port = std::to_string(HashString(getTopic()));
    } else {
        config_.ip   = config.ip;
        config_.port = std::to_string(config.port);
    }

    // if (config_.ip != "0.0.0.0") {
    //     const std::string& socket_address =
    //         "tcp://" + config_.ip + ":" + config_.port;
    //     LOG(INFO) << "create ZMQ Server " << socket_address;
    //     /* init sub */
    //     zmq_sub_socket_ =
    //         std::make_shared<zmq::socket_t>(zmq_context_, ZMQ_SUB);
    //     if (nullptr == zmq_sub_socket_) {
    //         LOG(ERROR) << "Failed to create zmq_sub_socket_!";
    //         return;
    //     }
    //     // message filter: subscribe to all incoming messages
    //     zmq_sub_socket_->setsockopt(ZMQ_SUBSCRIBE, "", 0);
    //     // messages shall be queued only to completed connections
    //     zmq_sub_socket_->setsockopt(ZMQ_IMMEDIATE, 1);
    //     // pending messages shall be discarded immediately when socket
    //     close() zmq_sub_socket_->setsockopt(ZMQ_LINGER, 0);
    //     zmq_sub_socket_->setsockopt(ZMQ_RCVTIMEO, config.timeout_ms);
    //     zmq_sub_socket_->connect(socket_address);
    // }
    /* init pub */
    zmq_pub_socket_ = std::make_shared<zmq::socket_t>(*zmq_context_, ZMQ_PUB);
    // pending messages shall be discarded immediately when socket close()
    zmq_pub_socket_->setsockopt(ZMQ_LINGER, 0);
    int hwm = 1;
    zmq_pub_socket_->setsockopt(ZMQ_SNDHWM, &hwm, sizeof(hwm));

    if (nullptr == zmq_pub_socket_) {
        LOG(ERROR) << "Failed to create zmq_pub_socket_!";
        return;
    }
    const std::string& socket_pub_address = "tcp://*:" + config_.port;
    zmq_pub_socket_->bind(socket_pub_address);

    LOG(INFO) << "Init ZMQ Sender successful, " << getTopic() << ": "
              << socket_pub_address;
}

adStatus_t CameraZMQSender::Send(const RawData& data) {
    if (!is_init_time_offset_) {
        offset_ns_            = 0;
        const char* env_value = std::getenv("launcher_modify_time");
        if (env_value != nullptr && strcasecmp(env_value, "true") == 0) {
            offset_ns_ = GetCurrentTimeNs() - data.time_ns;
        }
        is_init_time_offset_ = true;
    }
    uint8_t* data_ptr = data.data;
    size_t   data_len = data.cap_len;

    uint64_t cur_offset = 0;
    while (offset_ns_ != 0 && cur_offset <= data_len) {
        CameraHeader* header =
            reinterpret_cast<CameraHeader*>(data_ptr + cur_offset);
        if (header->crc32 != 0xFFFF || header->sync.sync0 != SYNCBYTES.sync0 ||
            header->sync.sync1 != SYNCBYTES.sync1) {
            break;
        }

        header->exposure_time_ns += offset_ns_;
        header->send_time_ns += offset_ns_;

        cur_offset += sizeof(CameraHeader);
        cur_offset += header->data_len;
    }
    LOG(INFO) << " name " << getTopic() << " send data size " << data.cap_len;

    return Send(reinterpret_cast<char*>(data.data), data.cap_len);
}

adStatus_t CameraZMQSender::Send(const char* data, size_t size) {
    int ret = zmq_pub_socket_->send(data, size);
    if (ret <= 0) {
        LOG(ERROR) << "cant send data by socket " << strerror(errno);
        return AD_INVALID_PARAM;
    } else {
        return AD_SUCCESS;
    }
}

adStatus_t CameraZMQSender::Send(const std::shared_ptr<RawData>& data) {
    return Send(*data);
}

}  // namespace common
}  // namespace hil
