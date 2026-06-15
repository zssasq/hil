#pragma once

#include <string>
#include <functional>
#include <memory>
#include <atomic>
#include <mutex>

#include "common/logging.h"

namespace hil {
namespace common {

class TransmitEval {
 public:
    TransmitEval();
    ~TransmitEval() = default;

    TransmitEval(TransmitEval&& other) noexcept;
    TransmitEval& operator=(TransmitEval&& other) noexcept;

    TransmitEval& operator+=(const uint64_t byte_size);

    double UpdateFrameRatio();
    void   Reset();

    inline double GetFrameRatio() const { return frame_ratio_.load(); }

    inline uint64_t GetFrameCounter() const { return frame_counter_.load(); }

    inline uint64_t GetMsgTimeNs() const { return msg_time_ns_.load(); }

    inline int64_t GetLatestTimeNs() const { return latest_diff_ns_.load(); }

    inline int64_t GetMaxTimeNs() const { return max_diff_ns_.load(); }
    inline int64_t GetMinTimeNs() const { return min_diff_ns_.load(); }

    inline double GetAvgMsgKb() const { return avg_msg_kb_.load(); }

 private:
    std::atomic<uint64_t> frame_counter_;
    std::atomic<uint64_t> msg_time_ns_;
    std::atomic<int64_t>  latest_diff_ns_;
    std::atomic<int64_t>  max_diff_ns_;
    std::atomic<int64_t>  min_diff_ns_;
    std::atomic<double>   frame_ratio_;
    std::atomic<double>   avg_msg_kb_;

    uint64_t last_time_ns_;
};

template <typename T>
using CallbackFunc = std::function<void(const std::shared_ptr<T>&)>;

class SubscriberBase {
 public:
    using MessageType = void;
    using Ptr         = std::shared_ptr<SubscriberBase>;

    inline const TransmitEval& GetTransmitEval() { return transmit_eval_; }

    inline const std::string& GetTopicName() const { return topic_name_; }

    virtual void TriggerUserCallback(const std::shared_ptr<void>& msg) const {}

 protected:
    explicit SubscriberBase(const std::string& topic_name);

    TransmitEval transmit_eval_;

    std::string topic_name_;
};

template <typename MessageT>
class Subscriber : public SubscriberBase {
 public:
    using MessageType = MessageT;
    using Ptr         = std::shared_ptr<Subscriber<MessageT>>;

    Subscriber(const std::string& topic_name, const CallbackFunc<MessageT>& cb)
        : SubscriberBase(topic_name), given_cb_(cb) {
        Subscriber<MessageT>* self = this;

        user_cb_ = [self](const std::shared_ptr<MessageT>& v) {
            // for calculate frame ratio
            // self->transmit_eval_ += sizeof(MessageT);
            self->transmit_eval_.UpdateFrameRatio();
            self->given_cb_(v);
        };

        thread_safed_user_cb_ = [self](const std::shared_ptr<MessageT>& v) {
            // if (!self->IsEnabled()) {
            //     return;
            // }
            if (!v) {
                LOG(INFO) << "Receive a failed-to-parse message in topic: "
                          << self->GetTopicName();
                return;
            }
            std::lock_guard<std::mutex> lock(self->cb_mtx_);
            self->user_cb_(v);
        };
    }

    virtual ~Subscriber() = default;

    inline const CallbackFunc<MessageT>& GetUserCb() const { return user_cb_; }
    inline const CallbackFunc<MessageT>& GetThreadSafedUserCb() const {
        return thread_safed_user_cb_;
    }

 protected:
    void TriggerUserCallback(const std::shared_ptr<void>& msg) const final {
        auto out_msg = std::static_pointer_cast<MessageT>(msg);
        thread_safed_user_cb_(out_msg);
    }

 private:
    std::mutex cb_mtx_;

    const CallbackFunc<MessageT> given_cb_;
    CallbackFunc<MessageT>       user_cb_;
    CallbackFunc<MessageT>       thread_safed_user_cb_;
};

}  // namespace common
}  // namespace hil