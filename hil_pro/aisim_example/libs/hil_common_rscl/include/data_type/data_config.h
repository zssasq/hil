#pragma once
#include <stdint.h>

namespace hil {
namespace common {
template <class DataType>
struct DataConfig {};

struct RawData;
template <>
struct DataConfig<RawData> {
    uint32_t length = 0;
};

struct TopicRawData;
template <>
struct DataConfig<TopicRawData> : public DataConfig<RawData> {};

}  // namespace common
}  // namespace hil
