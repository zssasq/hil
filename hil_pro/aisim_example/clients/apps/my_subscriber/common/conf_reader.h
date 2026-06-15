#pragma once

#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <utility>
#include <unordered_map>

#include <nlohmann/json.hpp>
#include <communication/common/types.h>

#include "common/utils.h"

namespace hil {
namespace common {

using hobot::communication::CommAttr;
using hobot::communication::ParticipantAttr;
using hobot::communication::PROTOCOL_HYBRID;
using hobot::communication::PROTOCOL_SHM;
using hobot::communication::PROTOCOL_ZMQ_TCP;
using hobot::communication::ProtocolType;

// 读取文件内容到字符串
inline std::string ReadFile(const std::string& file_path) {
    std::ifstream file(file_path);
    if (!file.is_open()) {
        throw std::runtime_error("Could not open file: " + file_path);
    }

    std::stringstream buffer;
    buffer << file.rdbuf();
    return buffer.str();
}

// 查找特定 topic 对应的 communication 对象
inline nlohmann::json FindCommunicationByTopic(
    nlohmann::json& json, const std::string& topic) {
    for (const auto& module : json["modules"]) {
        for (const auto& input : module["inputs"]) {
            if (input["topic"].template get<std::string>() == topic) {
                return input["communication"];
            }
        }
        for (const auto& output : module["outputs"]) {
            if (output["topic"].template get<std::string>() == topic) {
                return output["communication"];
            }
        }
    }
    return nlohmann::json{};  // 返回空的 Json 对象，如果没有找到
}

inline void GetCommunicationConf(
    const std::string& topic_to_find, CommAttr* attr, int* protocol) {
    *protocol = hobot::communication::PROTOCOL_HYBRID;
    static std::unordered_map<std::string, std::pair<CommAttr, int>> conf_map;

    if (conf_map.find(topic_to_find) != conf_map.end()) {
        const auto& topic_conf = conf_map.at(topic_to_find);
        *attr                  = topic_conf.first;
        *protocol              = topic_conf.second;
        return;
    }

    std::string rt_ctx_file =
        GetCurrentDir() + "/data/chery_config/runtime_context.json";
    std::string json_str = ReadFile(rt_ctx_file);

    // 解析 JSON
    std::string    err;
    nlohmann::json json = nlohmann::json::parse(json_str);

    nlohmann::json communication =
        FindCommunicationByTopic(json, topic_to_find);

    if (communication.is_null()) {
        std::cout << "Communication object not found for topic: "
                  << topic_to_find << std::endl;
        return;
    } else {
        std::cout << "Found communication object for topic: " << topic_to_find
                  << " | " << communication.dump() << std::endl;
    }
    int ctx_protocol = hobot::communication::PROTOCOL_HYBRID;
    if (communication["comm_protocol"].template get<std::string>() ==
        "zmq_tcp") {
        ctx_protocol = hobot::communication::PROTOCOL_ZMQ_TCP;
    }
    *protocol = ctx_protocol;
    CommAttr comm_attr;
    if (communication["comm_attr"].is_null() ||
        communication["comm_attr"]["participants"].is_null()) {
        return;
    }
    for (const auto& pattr_item : communication["comm_attr"]["participants"]) {
        ParticipantAttr pattr;
        pattr.participant_id_ = pattr_item["id"].template get<int>();
        comm_attr.participant_attrs_.emplace_back(pattr);
    }
    *attr                   = comm_attr;
    conf_map[topic_to_find] = std::make_pair(comm_attr, ctx_protocol);
}

}  // namespace common
}  // namespace hil
