#ifndef SIM_PERCEPTION_CORE_H
#define SIM_PERCEPTION_CORE_H

#include <memory>
#include <thread>
#include <atomic>
#include <functional>
#include "cppzmq/zmq.hpp"
#include "include/sim_config.hpp"

namespace senseAD
{
namespace sim
{

enum StatusCode {
    SUCCESS = 0,
    FAILED = 1
};


class SimPerceptionCore {
public:
    using DataRecvCallback = std::function<void(const std::string&, char*, size_t)>;

    explicit SimPerceptionCore(const SimConfig& config);

    ~SimPerceptionCore();


    StatusCode Init();

    StatusCode Destory();
    
    StatusCode Open();

    StatusCode Close();

    StatusCode SetCallback(DataRecvCallback callback);
private:
    void threadRecvData(const std::string& topic);

private:  
    using SocketMap_t = std::unordered_map<std::string, std::shared_ptr<zmq::socket_t>>;
    using ThreadMap_t = std::unordered_map<std::string, std::unique_ptr<std::thread>>;

    SimConfig config_;
    // ZMQ Configuration
    zmq::context_t zmq_context_;        
    SocketMap_t socket_map_;

    DataRecvCallback _callback = nullptr;

    std::atomic<bool> is_open_{false};
    std::atomic<bool> is_thread_enable_{false};
    ThreadMap_t thread_map_;
};

} // namespace sim
} // namespace senseAD

#endif // SIM_PERCEPTION_CORE_H