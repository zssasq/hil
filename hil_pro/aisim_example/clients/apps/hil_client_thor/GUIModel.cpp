#include "GUIModel.h"

#include "common/logging.h"
#include <SDL.h>

#include "components/radar_component.h"
// #include "components/camera_component.h"
#include "components/localization_component.h"
#include "components/object_component.h"
#include "components/lidar_gop_component.h"
#include "components/info_component.h"
#include "components/perception_component.h"
// #include "components/rcore_component.h"
#include "components/driver_model.h"

namespace {
constexpr static size_t k_plot_num = 1000;
constexpr static ImVec4 k_gray_color(0.5f, 0.5f, 0.5f, 0.4f);

}  // namespace

template <typename T>
void DrawPlotLine(const char* label,
    const PlotBuffer<T>&      plot_buffer,
    const std::pair<T, T>*    range = nullptr) {
    T min_val, max_val;
    if (range) {
        min_val = range->first;
        max_val = range->second;
    } else {
        min_val = plot_buffer.min();
        max_val = plot_buffer.max();

        T delta = (max_val - min_val);

        if (delta < std::numeric_limits<T>::epsilon()) {
            delta = min_val > 0.1 ? std::fabs(min_val) * 0.1f : 1;
        } else {
            delta = delta * 0.1;
        }

        delta = std::max(delta, 0.001f);

        min_val -= delta;
        max_val += delta;
    }

    ImPlot::SetupAxes(
        "", "", ImPlotAxisFlags_NoDecorations, ImPlotAxisFlags_None);
    ImPlot::SetupAxisLimits(ImAxis_Y1, min_val, max_val, ImPlotCond_Always);

    ImPlot::PlotLine(label, plot_buffer.data(), plot_buffer.capacity(), 1.0,
        1.0, ImPlotLineFlags_None, plot_buffer.offset());
}

MyGUIRunner::MyGUIRunner(std::vector<std::string> args)
    : aim::sim::runner_application::RunnerApplication(args),
      DO_RENDER_EVENT(SDL_RegisterEvents(1)) {}
MyGUIRunner::MyGUIRunner(int argc, char** argv)
    : MyGUIRunner(std::vector<std::string>(argv + 1, argv + argc)) {}

void MyGUIRunner::PreStart() {

    // m_tesla_acc.build_table();


    // size_t total_elements = m_tesla_acc.get_total_elements();
    // LOG(INFO)<< "Total elements: " << total_elements << std::endl;
    // LOG(INFO) << "acceleration map build.";

    // double acc_equivalent  = m_tesla_acc.query_acceleration( 2, 120);
    // LOG(INFO) << "Equivalent Acceleration: " << acc_equivalent << " mpss";

    // m_tesla_acc.export_table_to_csv("/home/stit21/ws/hil/hil_pro/aisim_example/clients/apps/hil_client_thor/tmp/acceleration_table.csv");

    auto ego_names = m_simulation->GetEgoVehicles();
    if (!ego_names.empty()) {
        m_ego =
            std::make_unique<aim::sim::ego_vehicle::interface::EgoVehicleProxy>(
                *m_simulation, *ego_names.begin());
    }

    InitHighLevelDriving();
    InitComponents();

    // control_state_ = std::make_shared<VehicleControlState>();
    // LOG(INFO) << "Main control_state_ ptr = " << control_state_.get();

    
    pb_veh_speed.resize(k_plot_num);
    pb_veh_accl.resize(k_plot_num);
    pb_aeb_accl_req.resize(k_plot_num);
    pb_strwheelangle.resize(k_plot_num);
    pb_strwheel_speed.resize(k_plot_num);
    pb_yawrate.resize(k_plot_num);
    pb_aeb_status.resize(k_plot_num);
    pb_fcw_status.resize(k_plot_num);
    pb_reserved.resize(k_plot_num);

    AddViewportCamera();

    m_sdl_thread = std::make_unique<std::thread>([=]() { SDL_Thread_Main(); });
}

void MyGUIRunner::PreStep() {}

void MyGUIRunner::PostStart() { LOG(INFO) << "MyGUIRunner PostStart"; }

void MyGUIRunner::PostStep() { LOG(INFO) << "MyGUIRunner PostStep"; }

void MyGUIRunner::AddViewportCamera() {
    m_viewport_camera = std::make_unique<
        aim::sim::viewport_camera::interface::ViewportCameraProxy>(
        *m_ego, "viewport_camera", [&](auto msg) {
            auto sh_msg = std::make_shared<decltype(msg)>(std::move(msg));
            std::atomic_store(&m_actual_image, sh_msg);
            SDL_Event event;
            event.type = DO_RENDER_EVENT;
            SDL_PushEvent(&event);
        });
    // m_viewport_camera2 = std::make_unique<
    //     aim::sim::viewport_camera::interface::ViewportCameraProxy>(
    //     *m_ego, "viewport_camera_top", [&](auto msg) {
    //         m_actual_image2 =
    //         std::make_shared<decltype(msg)>(std::move(msg));
    //     });
    // m_viewport_camera3 = std::make_unique<
    //     aim::sim::viewport_camera::interface::ViewportCameraProxy>(
    //     *m_ego, "viewport_camera_top_far", [&](auto msg) {
    //         m_actual_image3 =
    //         std::make_shared<decltype(msg)>(std::move(msg));
    //     });
}

void MyGUIRunner::PeriodicTask(const uint64_t time_ns) {
    // m_high_level_driving->EngageMode(m_driving_config.engage_mode);
    // m_high_level_driving->Activate(true);

    auto [throttle, throttle_type] = control_state_->GetThrottle();
    auto [brake, brake_type] = control_state_->GetBrake();
    LOG(INFO) << "GET LOOP BRAKE: " << brake;
    auto [steering, steering_type] = control_state_->GetSteering();

    // if (throttle > 0) {
    //     double acc_equivalent  = m_tesla_acc.query_acceleration( 0, 1234/9);
    //     LOG(INFO) << "Equivalent Acceleration: " << acc_equivalent;

    //     if (throttle_type == 5){ // torque (ACC)
    //         m_high_level_driving->Accelerate(throttle * 0.0012);
    //         LOG(INFO) << "ACC Accel";
    //     }
    //     else {
    //         m_high_level_driving->Accelerate(throttle);
    //         LOG(INFO) << "Other Accel";
    //     }
    // }
    // else if (brake < 0) {
    //     if (brake_type == 3) { // torque (ACC)
    //         m_high_level_driving->Accelerate(brake);
    //         LOG(INFO) << "ACC Brake";
    //     }
    //     else {
    //         m_high_level_driving->Accelerate(brake);
    //         LOG(INFO) << "Other Brake";
    //     }
    // }
    // else {
    //     m_high_level_driving->Accelerate(0);
    // }

    // if (throttle_type > 0 && brake_type > 0) {
    //     m_high_level_driving->Accelerate(throttle + brake);
    //     LOG(INFO) << "HAD control";
    // }
    if (throttle > 0)
    {
        m_high_level_driving->Accelerate(throttle);
        // LOG(INFO) << "Accel";
    }
    else if (brake < 0)
    {
        // m_high_level_driving->Accelerate(brake);
        m_high_level_driving->AccelerateMpss(brake);
        // LOG(INFO) << "Brake";
    }
    else {
        m_high_level_driving->Accelerate(0);
    }
    // m_high_level_driving->ShiftToGear(aim::sim::ego_vehicle::interface::VehicleGear::Reverse);
    
    m_high_level_driving->Steer(steering);
    LOG(INFO) << "MyGUIRunner::PeriodicTas: throttle=" << throttle << ", brake=" << brake << ", steering=" << steering << ", ns=" << time_ns;

}

void MyGUIRunner::InitComponents() {
    runtime_context_ =
        std::make_shared<hil::common::AiSimRuntimeContext>(m_ego);
    runtime_context_->IninSensors();

    // auto radar_config    = hil::components::RadarConfig{50};
    // auto radar_component = std::make_shared<hil::components::RadarComponent>(
    //     runtime_context_, radar_config);
    // components_.push_back(radar_component);

    // auto camera_config    = hil::components::CameraConfig{100};
    // auto camera_component =
    // std::make_shared<hil::components::CameraComponent>(
    //     runtime_context_, camera_config);
    // components_.push_back(camera_component);

    auto localization_config = hil::components::LocalizationConfig{10};
    auto localization_component =
        std::make_shared<hil::components::LocalizationComponent>(
            runtime_context_, localization_config);
    components_.push_back(localization_component);

    // auto fusion_config = hil::components::ObjectConfig{100};
    // auto fusion_component =
    //     std::make_shared<hil::components::ObjectComponent>(
    //         runtime_context_, fusion_config);
    // components_.push_back(fusion_component);
    
    // auto lidar_gop_config = hil::components::LidarGopConfig{100};
    // auto lidar_gop_component =
    //     std::make_shared<hil::components::LidarGopComponent>(
    //         runtime_context_, lidar_gop_config);
    // components_.push_back(lidar_gop_component);

    auto lidar_config = hil::components::LidarConfig{1000};
    auto lidar_component =
        std::make_shared<hil::components::LidarComponent>(
            runtime_context_, lidar_config);
    components_.push_back(lidar_component);

    auto udp_pub_config = hil::components::UDPPubConfig{15};
    auto udp_pub_component =
        std::make_shared<hil::components::UDPPubComponent>(
            runtime_context_, udp_pub_config);
    components_.push_back(udp_pub_component);

    // auto perception_config = hil::components::PerceptionConfig{10};//garren250918 100->10
    // auto perception_component = 
    //     std::make_shared<hil::components::PerceptionComponent>(runtime_context_, perception_config, control_state_);
    // components_.push_back(perception_component);

    auto driver_model_config = hil::components::DriverConfig{50};
    auto driver_model_component = 
        std::make_shared<hil::components::DriverComponent>(
            runtime_context_, driver_model_config, control_state_);
    components_.push_back(driver_model_component);

    // auto rcore_config    = hil::components::RcoreConfig{50};
    // auto rcore_component = std::make_shared<hil::components::RcoreComponent>(
    //     runtime_context_, rcore_config);
    // components_.push_back(rcore_component);

    auto radar_config = hil::components::RadarConfig{50};
    auto radar_component =
        std::make_shared<hil::components::RadarComponent>(
            runtime_context_, radar_config);
    components_.push_back(radar_component);

    for (auto& component : components_) {
        component->Init();
        component->Start();
    }

    auto task =
        std::bind(&MyGUIRunner::PeriodicTask, this, std::placeholders::_1);
    d_component_ = std::make_shared<hil::components::DrivingComponent>(
        std::chrono::milliseconds(10), task, control_state_);
    d_component_->Start();
}

void MyGUIRunner::InitHighLevelDriving() {
    m_driving_config.driver_id = "high_level_driving";
    m_driving_config.activate  = true;
    // m_driving_config.engage_mode = {};
    m_driving_config.engage_mode.m_longitudinal.m_enabled = true;
    m_driving_config.engage_mode.m_longitudinal.m_modifiers.m_use_emergency_brake = true;
    m_driving_config.engage_mode.m_longitudinal.m_modifiers.m_use_accel_decel =true;
    m_driving_config.engage_mode.m_lateral.m_enabled = true;
    m_driving_config.engage_mode.m_lateral.m_modifiers.m_use_steering_wheel_angle_req = true;

    m_high_level_driving = std::make_unique<
        aim::sim::high_level_driving::interface::HighLevelDrivingProxy>(
        *m_ego, "high_level_driving", m_driving_config);
    m_high_level_driving->EngageMode(m_driving_config.engage_mode);
}

void MyGUIRunner::SDL_Thread_Main() {
    SDL_Init(SDL_INIT_VIDEO);  // move the initialization to main function

    m_main_window =
        SDL_CreateWindow("Senseauto HIL Simulator", -700,
            400, 1400, 650, SDL_WINDOW_ALLOW_HIGHDPI);
    if (m_main_window == nullptr) {
        LOG(ERROR) << "SDL_CreateWindow error: " << SDL_GetError();
    }
    m_main_renderer =
        SDL_CreateRenderer(m_main_window, -1, SDL_RENDERER_SOFTWARE);
    if (m_main_renderer == nullptr) {
        LOG(ERROR) << "SDL error : " << SDL_GetError();
    }
    SDL_SetRenderDrawColor(m_main_renderer, 0, 0, 0, 255);
    SDL_RenderClear(m_main_renderer);
    SDL_RenderPresent(m_main_renderer);

    // Setup Dear ImGui context
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGui::StyleColorsDark();
    ImPlot::CreateContext();

    // Setup Platform/Renderer backends
    ImGui_ImplSDL2_InitForSDLRenderer(m_main_window, m_main_renderer);
    ImGui_ImplSDLRenderer2_Init(m_main_renderer);

    io = &ImGui::GetIO();

    try {
        for (;;) {
            SDL_Event event;
            if (SDL_WaitEvent(&event) == 0) {
                break;
            }

            if (event.type == SDL_QUIT) {
                break;
            }

            if (event.type == SDL_WINDOWEVENT &&
                event.window.event == SDL_WINDOWEVENT_CLOSE &&
                event.window.windowID == SDL_GetWindowID(m_main_window)) {
                break;
            }

            ImGui_ImplSDL2_ProcessEvent(&event);

            if (event.type == DO_RENDER_EVENT) {
                ImGui_ImplSDLRenderer2_NewFrame();
                ImGui_ImplSDL2_NewFrame();
                ImGui::NewFrame();

                UpdatePlotBuffer();

                DrawDebugInformation();
                // DrawLongitudinalGeneralInformation();
                // DrawLateralGeneralInformation();
                // DrawControllerGeneralInformation();

                DrawCameraWindows();
                DrawConsoleWindow();
                DrawSimulationInfoWindow();

                ImGui::Render();
                SDL_RenderSetScale(m_main_renderer,
                    io->DisplayFramebufferScale.x,
                    io->DisplayFramebufferScale.y);
                SDL_SetRenderDrawColor(m_main_renderer, 0, 0, 0, 255);
                SDL_RenderClear(m_main_renderer);

                ImGui_ImplSDLRenderer2_RenderDrawData(ImGui::GetDrawData());

                SDL_RenderPresent(m_main_renderer);
            }
        }
    } catch (const std::exception& e) {
        LOG(ERROR) << e.what();
    }

    ImGui_ImplSDLRenderer2_Shutdown();
    ImGui_ImplSDL2_Shutdown();
    ImGui::DestroyContext();

    if (m_main_renderer) {
        SDL_DestroyRenderer(m_main_renderer);
    }
    if (m_main_window) {
        SDL_DestroyWindow(m_main_window);
    }
    SDL_Quit();

    LOG(INFO) << "SDL thread exit";

    exit(0);
}

void MyGUIRunner::UpdatePlotBuffer() {
    pb_veh_speed.push_data(control_state_->GetSteering().first);
    // LOG(INFO) << "debugdrawing, 1: " << control_state_->GetSteering().first << " 2: " << control_state_->GetSteering().second; 

    // pb_veh_speed.push_data(chcan_ptr_->messages_tx[152]
    //                            .signals["ABS_ESP_1_VehicleSpeedVSOSig"]
    //                            .value);

    // pb_veh_accl.push_data(chcan_ptr_->messages_tx[33]
    //                           .signals["ACU_3_LongitudinalAcceleration"]
    //                           .value *
    //                       9.8f);

    // pb_strwheelangle.push_data(m_ego);
    // pb_strwheelangle.push_data(
    //     chcan_ptr_->messages_tx[306].signals["SAM_1_SteeringAngle"].value);
    // pb_strwheel_speed.push_data(
    //     chcan_ptr_->messages_tx[306].signals["SAM_1_SteeringAngleSpeed"].value);

    // pb_yawrate.push_data(
    //     chcan_ptr_->messages_tx[49].signals["ACU_2_YawRate"].value);

    // pb_aeb_status.push_data(
    //     dacan_ptr_->messages_rx[788].signals["ADS_2_AEBStatus"].value);

    // pb_aeb_accl_req.push_data(
    //     dacan_ptr_->messages_rx[325].signals["FCM_2_AebTarDec"].value);

    // pb_fcw_status.push_data(
    //     dacan_ptr_->messages_rx[788].signals["ADS_2_FCWStatus"].value);
}

void MyGUIRunner::DrawDebugInformation() {
    ImGui::SetNextWindowPos(ImVec2(0.0f, 0.0f), ImGuiCond_Once);
    ImGui::SetNextWindowSize(ImVec2(750.0f, 520.0f), ImGuiCond_Once);
    ImGui::Begin("Debug information");

    if (ImPlot::BeginPlot(
            "info", ImVec2(740.0f, 500.0f), ImPlotFlags_NoTitle)) {
        DrawPlotLine("info debug", pb_veh_speed);

        ImPlot::EndPlot();
    }
}

// Draws the longitidunal algorithm's general information
void MyGUIRunner::DrawLongitudinalGeneralInformation() {
    ImGui::SetNextWindowPos(ImVec2(0.0f, 0.0f), ImGuiCond_Once);
    ImGui::SetNextWindowSize(ImVec2(250.0f, 520.0f), ImGuiCond_Once);
    ImGui::Begin("Longitudinal information");

    if (ImPlot::BeginPlot(
            "Speed", ImVec2(240.0f, 150.0f), ImPlotFlags_NoTitle)) {
        DrawPlotLine("Speed(kph)", pb_veh_speed);

        ImPlot::EndPlot();
    }

    ImGui::Separator();

    if (ImPlot::BeginPlot(
            "Acceleration", ImVec2(240.0f, 150.0f), ImPlotFlags_NoTitle)) {
        DrawPlotLine("Accl(m/s2)", pb_veh_accl);
        ImPlot::PlotLine("Accl_AEB(m/s2)", pb_aeb_accl_req.data(),
            pb_aeb_accl_req.capacity(), 1.0f, 1.0, ImPlotLineFlags_None,
            pb_aeb_accl_req.offset());
        ImPlot::EndPlot();
    }

    // ImGui::SameLine(0.0f, 1.0f);
    ImGui::Separator();

    if (ImPlot::BeginPlot(
            "Reserved", ImVec2(240.0f, 150.0f), ImPlotFlags_NoTitle)) {
        std::pair<float, float> range{-5.0f, 5.0f};
        DrawPlotLine("Reserved", pb_reserved, &range);
        ImPlot::EndPlot();
    }

    ImGui::End();
}

// Draws the lateral algorithm's general information
void MyGUIRunner::DrawLateralGeneralInformation() {
    ImGui::SetNextWindowPos(ImVec2(252.0f, 0.0f), ImGuiCond_Once);
    ImGui::SetNextWindowSize(ImVec2(250.0f, 520.0f), ImGuiCond_Once);
    ImGui::SetNextWindowCollapsed(false, ImGuiCond_Once);
    ImGui::Begin("Lateral information");

    if (ImPlot::BeginPlot("SteeringWheelAngle", ImVec2(240.0f, 150.0f),
            ImPlotFlags_NoTitle)) {
        DrawPlotLine("StrWhlAng(deg)", pb_strwheelangle);
        ImPlot::EndPlot();
    }

    // ImGui::SameLine(0.0f, 1.0f);
    ImGui::Separator();

    if (ImPlot::BeginPlot("SteeringWheelAngleSpeed", ImVec2(240.0f, 150.0f),
            ImPlotFlags_NoTitle)) {
        DrawPlotLine("StrWhlAngSpeed(deg/s)", pb_strwheel_speed);
        ImPlot::EndPlot();
    }

    // ImGui::SameLine(0.0f, 1.0f);
    ImGui::Separator();

    if (ImPlot::BeginPlot(
            "YawRate", ImVec2(240.0f, 150.0f), ImPlotFlags_NoTitle)) {
        DrawPlotLine("YawRate(deg/s)", pb_yawrate);
        ImPlot::EndPlot();
    }

    ImGui::End();
}

// Draws the lateral algorithm's general information
void MyGUIRunner::DrawControllerGeneralInformation() {
    ImGui::SetNextWindowPos(ImVec2(505.0f, 0.0f), ImGuiCond_Once);
    ImGui::SetNextWindowSize(ImVec2(250.0f, 520.0f), ImGuiCond_Once);
    ImGui::SetNextWindowCollapsed(false, ImGuiCond_Once);
    ImGui::Begin("Controller information");

    if (ImPlot::BeginPlot(
            "AEB Status", ImVec2(240.0f, 150.0f), ImPlotFlags_NoTitle)) {
        std::pair<float, float> range{-1.f, 6.f};
        DrawPlotLine("AEB Status(enum)", pb_aeb_status, &range);

        ImPlot::EndPlot();
    }
    ImGui::Separator();

    if (ImPlot::BeginPlot(
            "FCW Status", ImVec2(240.0f, 150.0f), ImPlotFlags_NoTitle)) {
        std::pair<float, float> range{-1.f, 6.f};
        DrawPlotLine("FCW Status(enum)", pb_fcw_status, &range);
        ImPlot::EndPlot();
    }

    // ImGui::SameLine(0.0f, 1.0f);
    ImGui::Separator();

    if (ImPlot::BeginPlot(
            "AEB Deceleration", ImVec2(240.0f, 150.0f), ImPlotFlags_NoTitle)) {
        DrawPlotLine("AEB_accl_req(m/s2)", pb_aeb_accl_req);
        ImPlot::EndPlot();
    }

    ImGui::End();
}

void DrawCamera(const ImVec2& loc,
    const ImVec2&             size,
    const std::string&        title,
    const std::shared_ptr<aim::sim::viewport_camera::interface::CameraMessage>&
                  image_ptr,
    SDL_Texture*& texture,
    SDL_Renderer* render) {
    auto image_msg = std::atomic_load(&image_ptr);

    if (!image_msg) {
        return;
    }
    aim::sim::resources::camera::interface::ColorImage& image =
        *(image_msg->m_color_image);

    auto img_buffer = image.m_data.data();
    if (image.m_image_type ==
        aim::sim::resources::camera::interface::ImageType::ColorRGBA) {
        if (texture == nullptr) {
            texture = SDL_CreateTexture(render, SDL_PIXELFORMAT_ABGR8888,
                SDL_TEXTUREACCESS_STREAMING, image.m_width, image.m_height);
        }

        SDL_UpdateTexture(
            texture, NULL, image.m_data.data(), image.m_width * 4);
    } else if (image.m_image_type ==
               aim::sim::resources::camera::interface::ImageType::ColorRGB) {
        if (texture == nullptr) {
            texture = SDL_CreateTexture(render, SDL_PIXELFORMAT_RGB24,
                SDL_TEXTUREACCESS_STREAMING, image.m_width, image.m_height);
        }
        image.m_data.size();
        SDL_UpdateTexture(texture, NULL, img_buffer, image.m_width * 3);
    }

    ImGui::SetNextWindowPos(loc, ImGuiCond_Once);
    ImGui::SetNextWindowSize(size, ImGuiCond_Once);
    ImGui::SetNextWindowCollapsed((false), ImGuiCond_Once);
    ImGui::Begin(title.data());
    ImGui::Image(texture, ImVec2((float)image.m_width, (float)image.m_height));

    ImGui::End();
}

// Draws the viewport camera window
void MyGUIRunner::DrawCameraWindows() {
    DrawCamera(ImVec2(760.0f, 0.0f), ImVec2(640.0f, 520.0f), "Viewport Camera",
        m_actual_image, m_render_texture, m_main_renderer);
    // DrawCamera(ImVec2(760.0f, 400.0f), ImVec2(320.0f, 400.0f),
    //     "Viewport Camera2", m_actual_image2, m_render_texture2,
    //     m_main_renderer);
    // DrawCamera(ImVec2(1080.0f, 400.0f), ImVec2(320.0f, 400.0f),
    //     "Viewport Camera3", m_actual_image3, m_render_texture3,
    //     m_main_renderer);
}

// Draws the simulation info window
void MyGUIRunner::DrawSimulationInfoWindow() {
    ImGui::SetNextWindowPos(ImVec2(0.0f, 530.0f), ImGuiCond_Once);
    ImGui::SetNextWindowSize(ImVec2(360.0f, 120.0f), ImGuiCond_Once);
    ImGui::SetNextWindowCollapsed(false, ImGuiCond_Once);
    ImGui::Begin("Simulation info");

    ImGui::Text("       Time elapsed:   %.2f s, ", ImGui::GetTime());
    ImGui::Text("        Frame count:   %2d", ImGui::GetFrameCount());
    ImGui::Separator();
    ImGui::Text(
        "Application average:   %.3f ms/frame", 1000.0f / io->Framerate);
    ImGui::Text("                       %.2f FPS", io->Framerate);

    ImGui::End();
}

// Draws the ImGui debug console window
void MyGUIRunner::DrawConsoleWindow() {
    ImGui::SetNextWindowPos(ImVec2(365.0f, 530.0f), ImGuiCond_Once);
    ImGui::SetNextWindowSize(ImVec2(360.0f, 120.0f), ImGuiCond_Once);
    ImGui::SetNextWindowCollapsed((false), ImGuiCond_Once);
    ImGui::Begin("Debug console");

    // imgui_log.DrawLog();
    double spd = control_state_->GetSpd();
    ImGui::Text("current speed    : %.6f", spd*3.6);
    double cur = control_state_->GetCurvature();
    ImGui::Text("current curvature: %.6f", cur);

    ImGui::End();
}

