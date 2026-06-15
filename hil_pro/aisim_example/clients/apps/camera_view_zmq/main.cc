#include <iostream>
#include <memory>
#include <opencv2/opencv.hpp>
#include <cppzmq/zmq.hpp>
#include <glog/logging.h>

#include "common/camera_decode.h"
#include "data_type/raw_data.h"
#include "data_type/camera_image.h"
#include "common/utils.h"

void processFrame(
    hil::common::CameraDecode& decode, const hil::common::RawData& data) {
    // decode
    auto header = reinterpret_cast<hil::common::CameraHeader*>(data.data);
    std::cout << *header << std::endl;
    cv::Mat image;

    static bool is_init{false};
    if (!is_init) {
        is_init = header->frame_type == hil::common::FrameType::I;
    }

    if (is_init) {
        decode.Decode(data.data + sizeof(hil::common::CameraHeader),
            header->data_len, image);
        cv::Mat show_img;
        cv::resize(image, show_img, cv::Size(), 0.5f, 0.5f);
        cv::imshow("Video", show_img);
        cv::waitKey(1);
    }
}

int32_t GetPacket(
    std::shared_ptr<zmq::socket_t>& zmq_socket, hil::common::RawData* data) {
    size_t nbytes_read = 0u;

    zmq::message_t msg;
    bool           status = zmq_socket->recv(&msg);
    if (!status) {
        LOG(WARNING) << "recv message is failed";
        return -1;
    }

    if (!std::memmove(data->data, msg.data(), msg.size())) {
        LOG(INFO) << "memmove_s parameter is error";
        return -1;
    }
    nbytes_read = msg.size();

    data->time_ns = hil::common::GetCurrentTimeNs();

    data->cap_len = nbytes_read;

    return static_cast<int32_t>(nbytes_read);
}

void receive_frame_by_zmq(const std::string& ip, const std::string& port) {
    const std::string& socket_address = "tcp://" + ip + ":" + port;
    LOG(INFO) << "create ZMQ Server " << socket_address;
    /* init sub */
    zmq::context_t zmq_context(2);
    auto zmq_sub_socket = std::make_shared<zmq::socket_t>(zmq_context, ZMQ_SUB);
    if (nullptr == zmq_sub_socket) {
        LOG(ERROR) << "Failed to create zmq_sub_socket!";
        return;
    }
    // message filter: subscribe to all incoming messages
    zmq_sub_socket->setsockopt(ZMQ_SUBSCRIBE, "", 0);
    // messages shall be queued only to completed connections
    zmq_sub_socket->setsockopt(ZMQ_IMMEDIATE, 1);
    // pending messages shall be discarded immediately when socket close()
    zmq_sub_socket->setsockopt(ZMQ_LINGER, 0);
    zmq_sub_socket->setsockopt(ZMQ_RCVTIMEO, -1);
    zmq_sub_socket->connect(socket_address);

    hil::common::CameraDecode decode;

    // loop for receive
    hil::common::DataConfig<hil::common::RawData> d_conf{10000000};
    hil::common::RawData                          frame_data{d_conf};

    for (;;) {
        while (GetPacket(zmq_sub_socket, &frame_data) <= 0) {
        }
        processFrame(decode, frame_data);
    }
}

int main(int argc, char** argv) {
    receive_frame_by_zmq("127.0.0.1", "31132");
    return 0;
}
