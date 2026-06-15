#ifndef SIM_CONFIG_H
#define SIM_CONFIG_H

#include <vector>
#include <string>
#include <yaml-cpp/yaml.h>

namespace senseAD
{
namespace sim
{

struct SimConfig {
    std::string peer_host;
    // topics
    struct TopicItem_t {
        std::string name;
        uint16_t port{0};
    };
    std::vector<TopicItem_t> topics;
};

} // namespace sim   
} // namespace senseAD


// For load config
namespace YAML
{
    template<>
    struct convert<senseAD::sim::SimConfig::TopicItem_t> {
        static Node encode(const senseAD::sim::SimConfig::TopicItem_t & rhs) {
            Node node(NodeType::Map);
            node["name"] = rhs.name;
            node["port"] = rhs.port;
            return node;
        }

        static bool decode(const Node& node, senseAD::sim::SimConfig::TopicItem_t & rhs) {
            if (node.IsScalar()) {
                rhs.name = node.Scalar();
                rhs.port = 0;
            } else if (node.IsMap()) {
                if (node["name"]) rhs.name = node["name"].as<std::string>();
                if (node["port"]) rhs.port = node["port"].as<uint16_t>();
            } else {
                return false;
            }
            return true;
        }
    };
    
} // namespace YAML

#endif // SIM_CONFIG_H