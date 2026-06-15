#ifndef GUIMODEL_H
#define GUIMODEL_H

#include <vector>
#include <string>
#include <memory>
#include <algorithm>

#include <aimotive/simulator/viewport_camera/interface/viewport_camera_proxy.h>
#include <aimotive/simulator/high_level_driving/interface/high_level_driving_proxy.h>
#include <runner_application.h>

#include <SDL.h>
#include <imgui.h>
#include "imgui_impl_sdl.h"
#include "imgui_impl_sdlrenderer.h"
#include "imgui_extension/implot.h"
#include "imgui_extension/implot_internal.h"

#include "common/aisim_runtime_context.h"
#include "components/can_ch_component.h"
#include "components/can_da_component.h"
#include "components/driving_component.h"

// ImGui log struct
struct ImGuiLog {
    // Adds a log to the console
    // [in] fmt Console log(s)
    void AddLog(const char* fmt, ...) IM_FMTARGS(2) {
        va_list args;
        va_start(args, fmt);
        std::vector<char> buf(1024);
        vsnprintf(buf.data(), buf.size(), fmt, args);
        va_end(args);

        std::string log_entry = std::string(buf.data());
        if (!log_entry.empty() && log_entry.back() == '\n') {
            log_entry.pop_back();
        }

        logs.push_back(log_entry);

        // Ensure the console buffer only contains the last 100 lines
        while (logs.size() > 100) {
            logs.erase(logs.begin());
        }

        RebuildConsoleBuffer();
    }

    // Rebuilds the ImGuiTextBuffer from the logs
    void RebuildConsoleBuffer() {
        console_buffer.clear();
        line_offsets.clear();
        line_offsets.push_back(0);

        for (const std::string& log : logs) {
            int old_size = console_buffer.size();
            console_buffer.append(log.c_str(), log.c_str() + log.size());
            console_buffer.append("\n");
            for (int new_size = console_buffer.size(); old_size < new_size;
                 old_size++) {
                if (console_buffer[old_size] == '\n') {
                    line_offsets.push_back(old_size + 1);
                }
            }
        }
    }

    /// @brief Clears the console
    void Clear() {
        logs.clear();
        console_buffer.clear();
        line_offsets.clear();
        line_offsets.push_back(0);
    }

    /// @brief Draws the console
    void DrawLog() {
        ImGui::Begin("Debug console");

        bool clear = ImGui::Button("Clear");
        ImGui::SameLine();
        bool copy = ImGui::Button("Copy");
        ImGui::SameLine();
        text_filter.Draw("Filter", -100.0f);

        ImGui::Separator();

        if (ImGui::BeginChild("scrolling", ImVec2(0, 0), false,
                ImGuiWindowFlags_HorizontalScrollbar)) {
            if (clear) {
                Clear();
            }
            if (copy) {
                ImGui::LogToClipboard();
            }

            ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(0, 0));
            const char* buf     = console_buffer.begin();
            const char* buf_end = console_buffer.end();
            if (text_filter.IsActive()) {
                for (int line_no = 0; line_no < line_offsets.Size; line_no++) {
                    const char* line_start = buf + line_offsets[line_no];
                    const char* line_end =
                        (line_no + 1 < line_offsets.Size)
                            ? (buf + line_offsets[line_no + 1] - 1)
                            : buf_end;
                    if (text_filter.PassFilter(line_start, line_end)) {
                        ImGui::TextUnformatted(line_start, line_end);
                    }
                }
            } else {
                ImGuiListClipper clipper;
                clipper.Begin(line_offsets.Size);
                while (clipper.Step()) {
                    for (int line_no = clipper.DisplayStart;
                         line_no < clipper.DisplayEnd; line_no++) {
                        const char* line_start = buf + line_offsets[line_no];
                        const char* line_end =
                            (line_no + 1 < line_offsets.Size)
                                ? (buf + line_offsets[line_no + 1] - 1)
                                : buf_end;
                        ImGui::TextUnformatted(line_start, line_end);
                    }
                }
                clipper.End();
            }
            ImGui::PopStyleVar();

            if (ImGui::GetScrollY() >= ImGui::GetScrollMaxY()) {
                ImGui::SetScrollHereY(1.0f);
            }
        }
        ImGui::EndChild();
        ImGui::End();
    }

    std::vector<std::string> logs;  ///< Log entries

    ImGuiTextBuffer console_buffer;  ///< Console buffer
    ImVector<int>   line_offsets;    ///< Line offsets
    ImGuiTextFilter text_filter;     ///< Used to filter the console output
};

template <typename T>
class PlotBuffer {
 public:
    explicit PlotBuffer(size_t capacity)
        : data_(capacity, 0), head_(0), size_(0), min_idx(0), max_idx(0) {}
    PlotBuffer() : PlotBuffer(0) {}

    void resize(size_t capacity) { data_.resize(capacity); }

    size_t size() const { return size_; }

    size_t capacity() const { return data_.size(); }

    size_t push_data(const T val) {
        if (size_ < capacity()) {
            data_[size_] = val;
            if (size_ == 0 || val < data_[min_idx]) {
                min_idx = size_;
            }
            if (size_ == 0 || val > data_[max_idx]) {
                max_idx = size_;
            }
            size_++;
        } else {
            if (min_idx == head_ || max_idx == head_) {
                data_[head_] = val;
                auto [minIt, maxIt] =
                    std::minmax_element(data_.begin(), data_.end());
                min_idx = std::distance(data_.begin(), minIt);
                max_idx = std::distance(data_.begin(), maxIt);
            } else {
                data_[head_] = val;
                min_idx      = val < data_[min_idx] ? head_ : min_idx;
                max_idx      = val > data_[max_idx] ? head_ : max_idx;
                head_        = (head_ + 1) % capacity();
            }
        }

        return size_;
    }

    T get(size_t idx) const { return data_[(head_ + idx) % capacity()]; }

    T max() const { return data_[max_idx]; }
    T min() const { return data_[min_idx]; }

    T*       data() { return data_.data(); }
    const T* data() const { return data_.data(); }

    size_t head() const { return head_; }

    size_t offset() const {
        if (size_ < capacity()) {
            return size_;
        }
        return head_;
    }

 private:
    std::vector<T> data_;

    size_t head_;
    size_t size_;
    size_t min_idx, max_idx;
};

class MyGUIRunner : public aim::sim::runner_application::RunnerApplication {
 public:
    MyGUIRunner(std::vector<std::string> args);
    MyGUIRunner(int argc, char** argv);

 protected:
    void PreStart() override;

    void PostStart() override;

    void PreStep() override;

    void PostStep() override;

    void PeriodicTask(const uint64_t time_ns);

 private:
    void AddViewportCamera();

    void InitComponents();

    void InitHighLevelDriving();

    void UpdatePlotBuffer();

    void DrawLongitudinalGeneralInformation();

    void DrawLateralGeneralInformation();

    void DrawControllerGeneralInformation();

    void DrawCameraWindows();

    void DrawSimulationInfoWindow();

    void DrawConsoleWindow();

    void DrawVirtualCanIndicator(
        const std::shared_ptr<hil::components::CanData>& chcan_ptr,
        const std::shared_ptr<hil::components::CanData>& dacan_ptr);

    void SDL_Thread_Main();

 protected:
    std::shared_ptr<hil::common::AiSimRuntimeContext> runtime_context_;
    std::vector<std::shared_ptr<hil::components::BaseComponent>> components_;
    std::shared_ptr<hil::components::DrivingComponent>           d_component_;
    std::shared_ptr<hil::components::CanData>                    chcan_ptr_;
    std::shared_ptr<hil::components::CanData>                    dacan_ptr_;
    aim::sim::high_level_driving::interface::Config
        m_driving_config;  ///< Configuration for the High level driving plugin

    std::shared_ptr<
        aim::sim::high_level_driving::interface::HighLevelDrivingProxy>
        m_high_level_driving;  ///< High level driving plugin used to control
                               ///< the ego vehicle

 private:
    PlotBuffer<float> pb_veh_speed;
    PlotBuffer<float> pb_veh_accl;
    PlotBuffer<float> pb_aeb_accl_req;
    PlotBuffer<float> pb_strwheelangle;
    PlotBuffer<float> pb_strwheel_speed;
    PlotBuffer<float> pb_yawrate;
    PlotBuffer<float> pb_aeb_status;
    PlotBuffer<float> pb_fcw_status;
    PlotBuffer<float> pb_reserved;

    std::unique_ptr<aim::sim::viewport_camera::interface::ViewportCameraProxy>
        m_viewport_camera;  ///< Viewport camera used to get images from the
                            ///< simulation
    std::unique_ptr<aim::sim::viewport_camera::interface::ViewportCameraProxy>
        m_viewport_camera2;  ///< Viewport camera used to get images from the
                             ///< simulation
    std::unique_ptr<aim::sim::viewport_camera::interface::ViewportCameraProxy>
        m_viewport_camera3;  ///< Viewport camera used to get images from the
                             ///< simulation
    std::shared_ptr<aim::sim::viewport_camera::interface::CameraMessage>
        m_actual_image;  ///< Camera nessage to be displayed
    std::shared_ptr<aim::sim::viewport_camera::interface::CameraMessage>
        m_actual_image2;  ///< Camera nessage to be displayed
    std::shared_ptr<aim::sim::viewport_camera::interface::CameraMessage>
        m_actual_image3;

    SDL_Window*   m_main_window = nullptr;  ///< SDL Window to display the GUI
    SDL_Renderer* m_main_renderer =
        nullptr;  ///< SDL Renderer to render the GUI
    SDL_Texture* m_render_texture =
        nullptr;  ///< Texture to render the camera image
    SDL_Texture* m_render_texture2 =
        nullptr;  ///< Texture to render the camera image
    SDL_Texture* m_render_texture3 =
        nullptr;  ///< Texture to render the camera image

    ImGuiIO* io;  ///< ImGui IO used to communicate most settings to ImGUI
    ImGuiLog imgui_log;  ///< Log for the debug console

    float m_sensor_window_scale{6.0f};   ///< Scale for the sensor panel
    bool  m_use_birds_eye_view = false;  ///< Flag to enable birds eye view

    const uint32_t               DO_RENDER_EVENT;
    std::unique_ptr<std::thread> m_sdl_thread{nullptr};
};

#endif