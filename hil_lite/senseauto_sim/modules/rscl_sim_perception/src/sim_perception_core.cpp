
#include "include/sim_perception_core.hpp"

#include "ad_log/ad_log.hpp"
#include "ad_time/ad_time.hpp"

namespace {
constexpr static int32_t time_out_ms_k = 1000;
}

namespace senseAD {
namespace sim {

inline uint16_t HashString(const std::string& str) {
    const int p = 31;
    const int m = 65521;
    int64_t power_of_p = 1;
    int64_t hash_val = 0;
    for (size_t i = 0; i < str.length(); i++) {
        hash_val = (hash_val + (str[i] - 'a' + 1) * power_of_p) % m;
        power_of_p = (power_of_p * p) % m;
    }
    return (hash_val % m + m) % m;
}

SimPerceptionCore::SimPerceptionCore(const SimConfig& config)
    : config_(config) {}

SimPerceptionCore::~SimPerceptionCore() { this->Close(); }

StatusCode SimPerceptionCore::Init() {
    auto topic_number = config_.topics.size();
    zmq_context_ = zmq::context_t(topic_number);

    for (auto& topic_config : config_.topics) {
        auto zmq_socket =
            std::make_shared<zmq::socket_t>(zmq_context_, ZMQ_SUB);
        if (zmq_socket == nullptr) {
            AD_LERROR(SimPerceptionCore) << "ZMQ SUB init failed";
            return FAILED;
        }

        zmq_socket->setsockopt(ZMQ_IMMEDIATE, 1);
        zmq_socket->setsockopt(ZMQ_LINGER, 0);
        // zmq_socket->setsockopt(ZMQ_RCVTIMEO, time_out_ms_k);
        zmq_socket->setsockopt(ZMQ_SUBSCRIBE, "", 0);

        auto& topic_name = topic_config.name;
        auto& t_port = topic_config.port;
        uint16_t port = t_port == 0 ? HashString(topic_name) : t_port;
        std::string socket_addr =
            "tcp://" + config_.peer_host + ":" + std::to_string(port);

        try {
            bool connected = false;
            while (!connected) {
                zmq_socket->connect(socket_addr);
                if (zmq_socket->connected()) {
                    AD_LDEBUG(SimPerceptionCore)
                        << "Success connected to " << socket_addr;
                    connected = true;
                } else {
                    AD_LDEBUG(SimPerceptionCore)
                        << " connect to " << socket_addr
                        << " failed, will retry after 100ms";
                    std::this_thread::sleep_for(std::chrono::milliseconds(100));
                }
            }
            is_open_.store(true);
        } catch (const std::exception& e) {
            AD_LERROR(SimPerceptionCore)
                << "Can't subscribe data from " << socket_addr << " cause "
                << e.what();
            return FAILED;
        }

        socket_map_[topic_name] = zmq_socket;
    }

    return SUCCESS;
}

StatusCode SimPerceptionCore::Destory() {
    for (auto& iter : socket_map_) {
        auto& topic = iter.first;
        auto& zmq_socket = iter.second;
        if (nullptr != zmq_socket) {
            zmq_socket->close();
            zmq_socket.reset();
        }
    }
    return SUCCESS;
}

StatusCode SimPerceptionCore::Open() {
    // start thread for recv msgs
    auto res = Init();
    if (res != SUCCESS) {
        AD_LERROR(SimPerceptionCore) << "Init zmq socket error";
        return res;
    }

    if (_callback == nullptr) {
        AD_LERROR(SimPerceptionCore) << "can not get callback";
        return FAILED;
    }

    for (auto& iter : config_.topics) {
        auto& topic = iter.name;
        thread_map_[topic] = std::make_unique<std::thread>(
            &SimPerceptionCore::threadRecvData, this, topic);
        if (nullptr == thread_map_.at(topic)) {
            AD_LERROR(SimPerceptionCore) << "Failed to launch threadRecvData!";
            return FAILED;
        }
    }

    std::this_thread::sleep_for(senseAD::time::milliseconds(2000));
    if (is_thread_enable_.load() == false) {
        AD_LERROR(SimPerceptionCore) << "Thread exit: threadRecvData!";
        return FAILED;
    }
    return SUCCESS;
}

StatusCode SimPerceptionCore::Close() {
    if (is_thread_enable_.load()) {
        is_thread_enable_.store(false);

        for (auto& iter : thread_map_) {
            auto& topic = iter.first;
            auto& thread = iter.second;
            if (thread->joinable()) {
                AD_LINFO(SimPerceptionCore)
                    << "Wait " << topic << " thread join";
                thread->join();
            }
        }
    }
    if (is_open_.load()) {
        this->Destory();
        is_open_.store(false);
    }
    return SUCCESS;
}

StatusCode SimPerceptionCore::SetCallback(DataRecvCallback callback) {
    _callback = std::move(callback);
}

void SimPerceptionCore::threadRecvData(const std::string& topic) {
    is_thread_enable_.store(true);

    auto zmq_socket = socket_map_.at(topic);
    while (is_thread_enable_.load()) {
        zmq::message_t msg;
        if (!zmq_socket->recv(&msg)) {
            AD_LERROR(SimPerceptionCore) << "Recv data failed";
        }
        AD_LDEBUG(SimPerceptionCore) << "Recv msg len" << msg.size();
        _callback(topic, static_cast<char*>(msg.data()), msg.size());
    }
}

}  // namespace sim

}  // namespace senseAD
