#include "components/rcore_component.h"

#include <functional>
#include "common/utils.h"

namespace {}  // namespace

namespace hil {
namespace components {

bool RcoreComponent::OnInit() {
    fault_table_pub_ = context_->CreatePublisher<ZFaultTable>(
        "/cheryos/core_bridge/rcore_fault_table#0");

    fault_table_msg_ = fault_table_pub_->NewMessage();

    return true;
}

bool RcoreComponent::OnTick(const uint64_t nano_ts) {
    fault_table_msg_->proto.mutable_header()->set_frame_id(frame_id_);
    fault_table_msg_->proto.mutable_header()->set_sequence_num(frame_id_);
    fault_table_msg_->proto.mutable_header()->set_timestamp_ns(nano_ts);
    ++frame_id_;

    fault_table_pub_->Pub(fault_table_msg_);
    return true;
}

}  // namespace components
}  // namespace hil
