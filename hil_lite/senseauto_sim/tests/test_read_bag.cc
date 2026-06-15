
#include <iostream>
#include <ad_rscl/ad_rscl.h>
#include "ad_rscl/bag/multibag_reader.h"
#include "ad_rscl/bag/bag_reader.h"
#include "ad_msg_idl/perception/perception.capnp.h"
#include "ad_msg_idl/ad_gac/fusionlane.capnp.h"

namespace senseAD {
namespace sim {

using namespace senseAD;
using rscl::bag::BagReader;
using rscl::bag::BagReaderAttribute;
using rscl::bag::MultiBagReader;
using rscl::bag::MultiBagReaderAttribute;

template <class MSG>
std::shared_ptr<SendMsg<MSG>> parse_messgae(const std::vector<char>& inbuf) {
    auto rborrow = std::make_shared<senseAD::mw::BorrowedRawMessage>(
        inbuf.data(), inbuf.size(), nullptr);
    auto rmsg = std::make_shared<ReceivedMsg<MSG>>(rborrow);
    auto rmsg_reader = rmsg->Msg();

    std::cout << "frame id : " << rmsg_reader.getHeader().getFrameId().cStr()
              << std::endl
              << "seq :" << rmsg_reader.getHeader().getSeq() << std::endl
              << "sensor id :" << rmsg_reader.getSensorId() << std::endl;
    // 从 bytes 中创建具体的message
    auto wmsg = std::make_shared<SendMsg<MSG>>(rmsg_reader);
    return wmsg;

    // Write back
    // auto wout = wmsg->BorrowRaw();
    // wout->
    // if (outbuf->size() < wout->size) {
    //     outbuf->resize(wout->size);
    // }
    // *outsize = wout->size;
    // memcpy(&(*outbuf)[0], wout->data, wout->size);
}

void read_bag(const std::string& bag_filename) {
    std::cout << "bag file" << bag_filename << std::endl;
    BagReaderAttribute attr;
    attr.included_channels = {"/perception/fusion/object",
                              "/perception/fusionlane",
                              "/perception/nv_cameras/object"};
    auto bag_ = std::make_shared<BagReader>(bag_filename, attr);

    std::cout << "bag is_valid: " << bag_->IsValid() << std::endl;

    std::set<std::string> channels;
    for (const auto& c : bag_->GetChannelList()) {
        if (attr.excluded_channels.find(c) != attr.excluded_channels.end()) {
            std::cerr << "Channel [" << c
                      << "] is in excluded list, not adding to channel list\n";
            continue;
        }
        if (!attr.included_channels.empty()) {
            if (std::find(attr.included_channels.begin(),
                          attr.included_channels.end(),
                          c) == attr.included_channels.end()) {
                std::cout << "Included list is not empty and channel [" << c
                          << "] is not in included list, not adding to channel "
                             "list\n";
                continue;
            }
        }
        channels.emplace(c);
    }
    for (auto c : channels) {
        std::cout << "parse channel for [" << c << "]";

        std::cout << "message type: " << bag_->GetMessageType(c) << std::endl;
        std::cout << "message desc: " << bag_->GetDescriptor(c) << std::endl;
    }

    std::unordered_set<std::string> cnt;
    rscl::bag::ReadedMessage msg;
    do {
        bag_->ReadNextMessage(&msg);

        const auto& topic = msg.channel_name;
        const auto& time = msg.timestamp;

        if (topic == "/perception/fusion/object" ||
            topic == "/perception/nv_cameras/object") {
            parse_messgae<msg::perception::ObjectFrame>(msg.message_buffer);
            cnt.emplace(topic);
        }
    } while (cnt.size() < 2);
}

void read_bags(const std::vector<std::string>& bags_filename_) {
    MultiBagReaderAttribute attr;
    attr.included_channels = {"/perception/fusion/object",
                              "/perception/fusionlane",
                              "/perception/nv_cameras/object"};
    auto bag_ = std::make_shared<MultiBagReader>(bags_filename_, attr);

    std::cout << "bag is_valid: " << bag_->IsValid() << std::endl;

    std::set<std::string> channels;
    for (const auto& c : bag_->GetChannelList()) {
        if (attr.excluded_channels.find(c) != attr.excluded_channels.end()) {
            std::cerr << "Channel [" << c
                      << "] is in excluded list, not adding to channel list\n";
            continue;
        }
        if (!attr.included_channels.empty()) {
            if (std::find(attr.included_channels.begin(),
                          attr.included_channels.end(),
                          c) == attr.included_channels.end()) {
                std::cout << "Included list is not empty and channel [" << c
                          << "] is not in included list, not adding to channel "
                             "list\n";
                continue;
            }
        }
        channels.emplace(c);
    }

    for (auto c : channels) {
        std::cout << "parser channel [" << c << "]";
        std::cout << "message type: " << bag_->GetMessageType(c) << std::endl;
        std::cout << "message desc: " << bag_->GetDescriptor(c) << std::endl;
    }
}

}  // namespace sim
}  // namespace senseAD

int main(int argc, char** argv) {
    if (argc < 2) {
        std::cerr << "no input file\n";
    } else if (argc == 2) {
        std::string bag_file{argv[1]};
        senseAD::sim::read_bag(bag_file);
    } else {
        std::vector<std::string> bags_file(argc - 1);
        for (int i = 1; i < argc; i++) {
            std::string bag_file{argv[i]};
            bags_file.push_back(bag_file);
            std::cout << "bag file: '" << bag_file << "'" << std::endl;
        }
        senseAD::sim::read_bags(bags_file);
    }

    return 0;
}
