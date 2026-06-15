#pragma once
#include "components/base_component.h"

#include "common/runtime_context.h"

namespace hil {
namespace components {

struct SyncComponentConfig {};

class SyncComponent : public BaseComponent {
 public:
    virtual bool Init() override {}
    virtual bool Start() override {}
    virtual bool Stop() override {}

 protected:
    bool virtual OnInit() override {}
    bool virtual OnStart() override {}
    bool virtual OnStop() override {}

    std::shared_ptr<hil::common::RuntimeContext> context_;

    SyncComponentConfig* config_;
};

}  // namespace components
}  // namespace hil
