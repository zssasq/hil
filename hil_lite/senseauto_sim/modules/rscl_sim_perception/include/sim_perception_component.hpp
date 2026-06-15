
#ifndef SIM_PERCEPTION_COMPONET_H
#define SIM_PERCEPTION_COMPONET_H

#include "ad_rscl/ad_rscl.h"

namespace senseAD
{
namespace sim
{
class SimPerceptionCore;

class SimPerceptionComponent: public senseAD::rscl::component::TimerComponent {
    
public:
    SimPerceptionComponent() = default;
    virtual ~SimPerceptionComponent();

    bool OnInit() override;
    // bool OnReset() override;
    bool OnProc() override;
    void OnShutdown() override;

private:
    std::unordered_map<std::string, rscl::PublisherBase::Ptr>
        publishers_;
    std::shared_ptr<SimPerceptionCore> sim_perception_core_;

};

ASCL_REGISTER_COMPONENT(SimPerceptionComponent)

} // namespace sim
} // namespace senseAD

#endif