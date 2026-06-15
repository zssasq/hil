#include "components/camera_component.h"

#include <functional>
#include "common/utils.h"

namespace {
constexpr static int k_buffer_front = 3840 * 2160 * 3 / 2;
constexpr static int k_buffer_fish  = 1920 * 1536 * 3 / 2;
constexpr static int k_buffer_rear  = 1920 * 1280 * 3 / 2;
constexpr static int k_fish_width   = 1920;
constexpr static int k_fish_height  = 1536;

}  // namespace

namespace hil {
namespace components {

bool CameraComponent::OnInit() {
    pubs_.push_back(context_->CreatePublisher<ZImage>(
        "/cheryos/camera_service/enc/front_wide#0"));
    pubs_.push_back(context_->CreatePublisher<ZImage>(
        "/cheryos/camera_service/enc/front_main#0"));
    pubs_.push_back(context_->CreatePublisher<ZImage>(
        "/cheryos/camera_service/enc/rear_main#0"));
    pubs_.push_back(context_->CreatePublisher<ZImage>(
        "/cheryos/camera_service/enc/fish_front#0"));
    pubs_.push_back(context_->CreatePublisher<ZImage>(
        "/cheryos/camera_service/enc/fish_rear#0"));
    pubs_.push_back(context_->CreatePublisher<ZImage>(
        "/cheryos/camera_service/enc/fish_left#0"));
    pubs_.push_back(context_->CreatePublisher<ZImage>(
        "/cheryos/camera_service/enc/fish_right#0"));

    encoders_.push_back(
        std::make_shared<common::CameraEncoder>(960, 540, 3840, 2160));
    encoders_.push_back(
        std::make_shared<common::CameraEncoder>(960, 540, 3840, 2160));
    encoders_.push_back(
        std::make_shared<common::CameraEncoder>(960, 640, 1920, 1280));

    buffer_.push_back(std::string(k_buffer_front, 0));
    buffer_.push_back(std::string(k_buffer_front, 0));
    buffer_.push_back(std::string(k_buffer_rear, 0));
    buffer_.push_back(std::string(k_buffer_fish, 0));

    context_->CreateSubscriber<assc::ColorImageMessage>(
        "/sensors_camera/enc_front_wide",
        std::bind(
            &CameraComponent::ProcessCamera, this, 0, std::placeholders::_1));
    context_->CreateSubscriber<assc::ColorImageMessage>(
        "/sensors_camera/enc_front_main",
        std::bind(
            &CameraComponent::ProcessCamera, this, 1, std::placeholders::_1));
    context_->CreateSubscriber<assc::ColorImageMessage>(
        "/sensors_camera/enc_rear_main",
        std::bind(
            &CameraComponent::ProcessCamera, this, 2, std::placeholders::_1));

    empty_fish_msg_ = BuildEmptyCameraMsg(3, k_fish_width, k_fish_height);
    frame_ids_.resize(7);

    return true;
}

bool CameraComponent::OnTick(const uint64_t nano_ts) {
    for (int i = 3; i < pubs_.size(); ++i) {
        ProcessFishCamera(i, nano_ts);
    }
    return true;
}

void CameraComponent::ProcessCamera(
    const int i, const std::shared_ptr<assc::ColorImageMessage> image) {
    auto  time_ns   = hil::common::GetCurrentTimeNs();
    auto& publisher = pubs_[i];
    auto& encoder   = encoders_[i];
    auto& buffer    = buffer_[i];

    auto  msg         = publisher->NewMessage();
    auto& color_image = image->m_color_image;

    zark::common::Header* header = msg->proto.mutable_header();
    header->set_timestamp_ns(time_ns);
    header->set_sequence_num(image->m_sequence_number);
    header->set_frame_id(image->m_sequence_number);

    msg->proto.set_width(encoder->GetWidth());
    msg->proto.set_height(encoder->GetHeight());
    msg->proto.set_channel(0);
    msg->proto.set_time_stamp(time_ns / 1000000);
    // msg->proto.set_cam_id("");
    // camera_param
    // image_counter
    // status
    msg->proto.set_frame_id(image->m_sequence_number);
    msg->proto.set_time_stamp_us(time_ns / 1000);
    // embed_info
    msg->proto.set_format(32);
    // step
    // hw_time_stamp
    // isp_param

    const auto ori_data      = color_image.m_data.data();
    const auto ori_data_size = color_image.m_data.size();

    auto encode_image_size =
        encoder->Encode(ori_data, ori_data_size, (uint8_t*)(buffer.data()));
    hobot::message::spDataRef data = std::make_shared<hobot::message::DataRef>(
        buffer.data(), encode_image_size);

    msg->SetData(data);

    publisher->Pub(msg);

    auto elapsed = hil::common::GetCurrentTimeNs() - time_ns;

    LOG(INFO) << "Sensor name: " << image->m_name
              << ", Camera name : " << image->m_color_image.m_name
              << "\n\tTimestamp : " << time_ns
              << " , frame number: " << image->m_sequence_number
              << ", pixel fmt : " << image->m_color_image.m_image_type
              << "\n\tResolution : " << image->m_color_image.m_width << "x"
              << image->m_color_image.m_height << " -> " << encoder->GetWidth()
              << "x" << encoder->GetHeight()
              << " , Data size: " << ori_data_size << " -> "
              << encode_image_size << " , Elapsed : " << elapsed;
}

std::shared_ptr<PubMsg> CameraComponent::BuildEmptyCameraMsg(
    int i, int w, int h) {
    auto& publisher = pubs_[i];
    auto& buffer    = buffer_[i];

    auto msg = publisher->NewMessage();

    msg->proto.set_width(w);
    msg->proto.set_height(h);
    msg->proto.set_channel(0);
    // msg->proto.set_time_stamp(time_ns / 1000000);
    // msg->proto.set_cam_id("");
    // camera_param
    // image_counter
    // status
    // msg->proto.set_frame_id(image->m_sequence_number);
    // msg->proto.set_time_stamp_us(time_ns / 1000);
    // embed_info
    msg->proto.set_format(32);
    // step
    // hw_time_stamp
    // isp_param

    const auto ori_data      = buffer.data();
    const auto ori_data_size = w * h * 3 / 2;

    hil::common::CameraEncoder encoder(w, h, 10);
    auto                       encode_image_size = encoder.Encode(
        (uint8_t*)ori_data, ori_data_size, (uint8_t*)(buffer.data()));
    hobot::message::spDataRef data = std::make_shared<hobot::message::DataRef>(
        buffer.data(), encode_image_size);

    msg->SetData(data);
    return msg;
}
void CameraComponent::ProcessFishCamera(int i, uint64_t time_ns) {
    auto& publisher = pubs_[i];
    auto& msg       = empty_fish_msg_;
    msg->proto.set_frame_id(frame_ids_[i]++);

    msg->proto.set_time_stamp(time_ns / 1000000);
    msg->proto.set_time_stamp_us(time_ns / 1000);

    publisher->Pub(msg);

    LOG(INFO) << "Fish " << i << ", frame: " << frame_ids_[i]
              << ", data size: " << msg->GetData()->GetDataSize();
}

}  // namespace components
}  // namespace hil
