
#include "include/sim_perception_component.hpp"

#include "include/sim_perception_core.hpp"
#include "ad_msg_idl/perception/perception.capnp.h"
#include "ad_msg_idl/ad_gac/fusionlane.capnp.h"

namespace senseAD {
namespace sim {

#ifndef GET_RSCL_PARAM
#define GET_RSCL_PARAM(param, variable)                         \
    if (!GetParam(param, variable)) {                           \
        AD_LERROR(SimPerception) << param << " not specified."; \
        return false;                                           \
    }
#endif
#ifndef GET_RSCL_PARAM_OR
#define GET_RSCL_PARAM_OR(param, variable, default_value) \
    if (!GetParam(param, variable)) {                     \
        variable = default_value;                         \
    }
#endif

enum class MsgType { Unknow = 0, FusionObject, NvCameraObject, FusionLane };
static std::unordered_map<std::string, MsgType> TopicMapping{
    {"/perception/fusion/object", MsgType::FusionObject},
    {"/perception/nv_cameras/object", MsgType::NvCameraObject},
    {"/perception/fusionlane", MsgType::FusionLane}};

template <class MSG>
std::shared_ptr<SendMsg<MSG>> recv_messgae(const char* data, size_t size) {
    auto rborrow =
        std::make_shared<senseAD::mw::BorrowedRawMessage>(data, size, nullptr);
    auto rmsg = std::make_shared<ReceivedMsg<MSG>>(rborrow);
    auto rmsg_reader = rmsg->Msg();
    auto wmsg = std::make_shared<SendMsg<MSG>>(rmsg_reader);
    return wmsg;
}

SimPerceptionComponent::~SimPerceptionComponent() { this->Shutdown(); }

bool SimPerceptionComponent::OnInit() {
    SimConfig config;

    GET_RSCL_PARAM("peer_host", config.peer_host);
    GET_RSCL_PARAM("topics", config.topics);

    for (auto& topic_config : config.topics) {
        auto& topic_name = topic_config.name;
        if (TopicMapping.find(topic_name) == TopicMapping.end()) {
            AD_LINFO(SimPerception)
                << "topic name is invalid, please check config file";
            continue;
        }
        auto msg_type = TopicMapping.at(topic_name);

        rscl::comm::PublisherConf conf;
        conf.mutable_qos_profile()->set_depth(1);
        switch (msg_type) {
            case MsgType::FusionObject:
                conf.set_msg_type(rscl::common::GetCapnTypename<
                                  msg::perception::ObjectFrame>());
                conf.set_msg_descriptor(rscl::common::GetCapnDescriptor<
                                        msg::perception::ObjectFrame>());
                break;
            case MsgType::NvCameraObject:
                conf.set_msg_type(rscl::common::GetCapnTypename<
                                  msg::perception::ObjectFrame>());
                conf.set_msg_descriptor(rscl::common::GetCapnDescriptor<
                                        msg::perception::ObjectFrame>());
                break;
            case MsgType::FusionLane:
                conf.set_msg_type(rscl::common::GetCapnTypename<
                                  gac::rscl::fusionlane::FusionLane>());
                conf.set_msg_descriptor(rscl::common::GetCapnDescriptor<
                                        gac::rscl::fusionlane::FusionLane>());
                break;
            default:
                break;
        }
        publishers_[topic_name] =
            InnerNode()->CreatePublisher<rscl::comm::RawMessage>(topic_name,
                                                                 conf);
    }

    sim_perception_core_ = std::make_shared<SimPerceptionCore>(config);

    sim_perception_core_->SetCallback(
        [this](const std::string& topic, char* data, size_t len) {
            AD_LINFO(SimPerception) << "recv data";
            auto pub = publishers_.at(topic);

            auto send_msg = std::make_shared<SendMsg<rscl::comm::RawMessage>>();
            send_msg->MsgBuilder() = {data, len};
            auto code = pub->Publish(send_msg);
        });

    if (SUCCESS != sim_perception_core_->Open()) {
        return false;
    }
    return true;
}

// bool SimPerceptionComponent::OnReset() {

// }

bool SimPerceptionComponent::OnProc() {}
void SimPerceptionComponent::OnShutdown() { sim_perception_core_->Close(); }

}  // namespace sim
}  // namespace senseAD
