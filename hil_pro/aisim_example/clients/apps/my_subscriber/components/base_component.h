#pragma once

namespace hil {
namespace components {

class BaseComponent {
 public:
    BaseComponent() = default;
    virtual ~BaseComponent() {}

    bool virtual Start() = 0;

    bool virtual Stop() = 0;

    bool virtual Init() = 0;

 protected:
    bool virtual OnInit() = 0;

    bool virtual OnStart() = 0;

    bool virtual OnStop() = 0;
};

}  // namespace components
}  // namespace hil
