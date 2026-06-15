#pragma once

#include <vector>
#include <any>

#include "data_type/raw_data.h"
#include "data_type/status.h"

namespace hil {
namespace common {

class BaseSender {
 public:
    BaseSender()                     = default;
    BaseSender(const BaseSender& rh) = delete;

    virtual ~BaseSender();

    BaseSender& operator=(const BaseSender&) = delete;

    virtual adStatus_t Send(const RawData& data)           = 0;
    virtual adStatus_t Send(const char* data, size_t size) = 0;

    inline const std::string getTopic() const { return topic_name_; }
    inline void              Topic(const std::string& v) { topic_name_ = v; }

    std::vector<std::string> GetRecvIPs() const;

 private:
    std::string topic_name_;
};

}  // namespace common
}  // namespace hil
