/*
Copyright 2025, AIMOTIVE

This software is aiMotive Kft ("AIMOTIVE") copyrighted materials, and your use is governed by the
express license under which they were provided to you ("License"), either under End User License Agreement,
or Software License Agreement for the use of aiSim as the case may be.
*/

#include <runner_application.h>

#include <aimotive/simulator/utils/simutils/interface/cli_args.h>
#include <aimotive/simulator/high_level_driving/interface/high_level_driving_proxy.h>
#include "aimotive/simulator/viewport_camera/interface/viewport_camera_messages.h"
#include "aimotive/simulator/viewport_camera/interface/viewport_camera_proxy.h"

#include "algorithms/acc.h"
#include "algorithms/cruise_control.h"
#include "algorithms/lane_change.h"
#include "algorithms/lane_keeping.h"

#include <glm/vec2.hpp>
#include <glm/mat2x2.hpp>
#include <glm/trigonometric.hpp>
#include <glm/gtc/quaternion.hpp>
#include <glm/vec3.hpp>

#include <imgui.h>
#include "imgui_impl_sdl2.h"
#include "imgui_impl_sdlrenderer2.h"

#include <SDL.h>

/// @brief Parses the command line arguments for the algorithms
class AlgorithmCommandLineParser : public args::ArgumentParser
{
public:
    /// @brief Constructor
    AlgorithmCommandLineParser()
        : args::ArgumentParser("Driver algorithm configurator")
    {
    }

    args::ValueFlag<std::string> algorithm_type_lateral = args::ValueFlag<std::string>(
        *this,
        "algorithm_type_lateral",
        "Select a lateral algorithm type",
        { "algorithm_type_lateral" });  ///< Lateral algorithm type
    args::ValueFlag<std::string> algorithm_type_longitudinal = args::ValueFlag<std::string>(
        *this,
        "algorithm_type_longitudinal",
        "Select a longitudinal algorithm type",
        { "algorithm_type_longitudinal" });  ///< Longitudinal algorithm type
    args::ValueFlag<float> acc_default_spacing = args::ValueFlag<float>(
        *this,
        "default_spacing",
        "Set the default spacing for the ACC algorithm",
        { "default_spacing" },
        10.0f);  ///< Default spacing for ACC algorithm
    args::ValueFlag<float> acc_speed_limit =
        args::ValueFlag<float>(*this, "speed_limit", "Set the speed limit for the ACC algorithm", { "speed_limit" }, 20.0f);  ///< Speed limit for ACC algorithm
    args::ValueFlag<float> cruise_control_target_speed = args::ValueFlag<float>(
        *this,
        "target_speed",
        "Set the target speed for the Cruise Control algorithm",
        { "target_speed" },
        10.0f);  ///< Target speed for Cruise Control algorithm
    args::ValueFlag<float> safety_distance_seconds = args::ValueFlag<float>(
        *this,
        "safety_distance_seconds",
        "Set the safety distance for the ACC and Lane change algorithm",
        { "safety_distance_seconds" },
        2.5f);  ///< Safety distance for ACC and Lane change algorithm
};

/// @brief Parses the command line arguments for the driver application
class AlgorithmDriverCommandLineParser : public args::ArgumentParser
{
public:
    /// @brief Constructor
    AlgorithmDriverCommandLineParser()
        : args::ArgumentParser(
            R"(For example: --algorithm_args="--algorithm_type_longitudinal=cruise_control --target_speed=15 --algorithm_type_lateral=pd_lane_keeping" --driver_args="--stepped=40000")")
    {
    }

    /// @brief Parses the command line arguments
    static std::shared_ptr<AlgorithmDriverCommandLineParser> ParseArgs(int argc, char** argv)
    {
        std::shared_ptr<AlgorithmDriverCommandLineParser> argparser = std::make_shared<AlgorithmDriverCommandLineParser>();
        try
        {
            std::vector<std::string> args(argv + 1, argv + argc);
            argparser->ParseCLI(args);
        } catch (const args::Completion& e)
        {
            std::cout << e.what() << std::endl;
            return nullptr;
        } catch (const args::Help&)
        {
            PrintHelp();
            return nullptr;
        } catch (const args::ParseError& e)
        {
            std::cerr << e.what() << std::endl;
            PrintHelp();
            return nullptr;
        } catch (const args::Error& e)
        {
            std::cerr << e.what() << std::endl;
            return nullptr;
        }

        return argparser;
    }

    /// @brief Prints the help menu
    static void PrintHelp()
    {
        std::cout << AlgorithmDriverCommandLineParser() << std::endl;
        std::cout << "----------------------------------------------------------------------------------" << std::endl;
        std::cout << "The available flags for \"--algorithm_args=\":" << std::endl;
        std::cout << AlgorithmCommandLineParser() << std::endl;
    }

    args::HelpFlag m_help = args::HelpFlag(*this, "help", "Display this help menu", { 'h', "help" });  ///< Help flag
    args::ValueFlag<std::string> m_algorithm_args =
        args::ValueFlag<std::string>(*this, "--key value --flag", "CLI arguments to select an algorithm type ", { "algorithm_args" });  ///< Algorithm arguments
    args::ValueFlag<std::string> m_driver_args =
        args::ValueFlag<std::string>(*this, "--key value --flag", "CLI arguments passed to Driver Application", { "driver_args" });  ///< Driver arguments
};

/// @brief ImGui log struct
struct ImGuiLog
{
    /// @brief Adds a log to the console
    /// @param[in] fmt Console log(s)
    void AddLog(const char* fmt, ...) IM_FMTARGS(2)
    {
        va_list args;
        va_start(args, fmt);
        std::vector<char> buf(1024);
        vsnprintf(buf.data(), buf.size(), fmt, args);
        va_end(args);

        std::string log_entry = std::string(buf.data());
        if (!log_entry.empty() && log_entry.back() == '\n')
        {
            log_entry.pop_back();
        }

        logs.push_back(log_entry);

        // Ensure the console buffer only contains the last 100 lines
        while (logs.size() > 100)
        {
            logs.erase(logs.begin());
        }

        RebuildConsoleBuffer();
    }

    /// @brief Rebuilds the ImGuiTextBuffer from the logs
    void RebuildConsoleBuffer()
    {
        console_buffer.clear();
        line_offsets.clear();
        line_offsets.push_back(0);

        for (const std::string& log : logs)
        {
            int old_size = console_buffer.size();
            console_buffer.append(log.c_str(), log.c_str() + log.size());
            console_buffer.append("\n");
            for (int new_size = console_buffer.size(); old_size < new_size; old_size++)
            {
                if (console_buffer[old_size] == '\n')
                {
                    line_offsets.push_back(old_size + 1);
                }
            }
        }
    }

    /// @brief Clears the console
    void Clear()
    {
        logs.clear();
        console_buffer.clear();
        line_offsets.clear();
        line_offsets.push_back(0);
    }

    /// @brief Draws the console
    void DrawLog()
    {
        ImGui::Begin("Debug console");

        bool clear = ImGui::Button("Clear");
        ImGui::SameLine();
        bool copy = ImGui::Button("Copy");
        ImGui::SameLine();
        text_filter.Draw("Filter", -100.0f);

        ImGui::Separator();

        if (ImGui::BeginChild("scrolling", ImVec2(0, 0), false, ImGuiWindowFlags_HorizontalScrollbar))
        {
            if (clear)
            {
                Clear();
            }
            if (copy)
            {
                ImGui::LogToClipboard();
            }

            ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(0, 0));
            const char* buf = console_buffer.begin();
            const char* buf_end = console_buffer.end();
            if (text_filter.IsActive())
            {
                for (int line_no = 0; line_no < line_offsets.Size; line_no++)
                {
                    const char* line_start = buf + line_offsets[line_no];
                    const char* line_end = (line_no + 1 < line_offsets.Size) ? (buf + line_offsets[line_no + 1] - 1) : buf_end;
                    if (text_filter.PassFilter(line_start, line_end))
                    {
                        ImGui::TextUnformatted(line_start, line_end);
                    }
                }
            }
            else
            {
                ImGuiListClipper clipper;
                clipper.Begin(line_offsets.Size);
                while (clipper.Step())
                {
                    for (int line_no = clipper.DisplayStart; line_no < clipper.DisplayEnd; line_no++)
                    {
                        const char* line_start = buf + line_offsets[line_no];
                        const char* line_end = (line_no + 1 < line_offsets.Size) ? (buf + line_offsets[line_no + 1] - 1) : buf_end;
                        ImGui::TextUnformatted(line_start, line_end);
                    }
                }
                clipper.End();
            }
            ImGui::PopStyleVar();

            if (ImGui::GetScrollY() >= ImGui::GetScrollMaxY())
            {
                ImGui::SetScrollHereY(1.0f);
            }
        }
        ImGui::EndChild();
        ImGui::End();
    }

    std::vector<std::string> logs;   ///< Log entries
    ImGuiTextBuffer console_buffer;  ///< Console buffer
    ImVector<int> line_offsets;      ///< Line offsets
    ImGuiTextFilter text_filter;     ///< Used to filter the console output
};


/// @brief MyDriverApplication used to run the simulation with the selected driving algorithms
class MyDriverApplication : public ::aim::sim::runner_application::RunnerApplication
{
public:
    using RunnerApplication::RunnerApplication;

    /// @brief Initializes the driving algorithms
    /// @param[in] algorithms The driving algorithms to be used
    void RegisterAlgorithms(std::pair<std::unique_ptr<DrivingAlgorithm>, std::unique_ptr<DrivingAlgorithm>>& algorithms)
    {
        m_init_functions.first = algorithms.first->GetInitFunction();
        m_drive_functions.first = algorithms.first->GetDriveFunction();

        m_init_functions.second = algorithms.second->GetInitFunction();
        m_drive_functions.second = algorithms.second->GetDriveFunction();
    }

    /// @brief Sets the driving algorithms
    /// @param[in] algorithms The driving algorithms to be used
    void SetDrivingAlgorithms(std::pair<std::unique_ptr<DrivingAlgorithm>, std::unique_ptr<DrivingAlgorithm>>& algorithms)
    {
        m_driving_algorithms.first = algorithms.first.get();
        m_driving_algorithms.second = algorithms.second.get();

        if (!IsValidCombination(m_driving_algorithms.first, m_driving_algorithms.second))
        {
            throw std::runtime_error("Use a combination of one lateral and one longitudinal algorithm!");
        }
    }

    /// @brief Returns the time step of the simulation
    /// @return The time step of the simulation
    aim::sim::time::Duration GetStepTime()
    {
        m_cmd_line.ParseCLI(m_args);
        return m_cmd_line.m_stepped.Get();
    }

private:
    /// @brief Function which is executed before the simulation starts
    /// @details Initializes the driving algorithms, the high level driving, the GUI and the viewport camera
    void PreStart() override
    {
        std::cout << "My driver: Initializing driving algorithms" << std::endl;
        AddEgoToDrivingAlgorithms();
        InitHighLevelDriving();

        std::invoke(m_init_functions.first);
        std::invoke(m_init_functions.second);

        InitGui();
        AddViewportCamera();
    }

    /// @brief Function which is executed before each simulation step
    /// @details Drives the vehicle
    void PreStep() override
    {
        std::cout << "My driver: Driving vehicle" << std::endl;
        m_high_level_driving->Steer(m_drive_functions.first());
        m_high_level_driving->Accelerate(m_drive_functions.second());
    }

    /// @brief Function which is executed after each simulation step
    /// @details Draws the GUI
    void PostStep() override
    {
        SDL_Event event;
        while (SDL_PollEvent(&event))
        {
            ImGui_ImplSDL2_ProcessEvent(&event);
            if (event.type == SDL_QUIT)
            {
                ImGui_ImplSDLRenderer2_Shutdown();
                ImGui_ImplSDL2_Shutdown();
                ImGui::DestroyContext();

                SDL_DestroyRenderer(m_main_renderer);
                SDL_DestroyWindow(m_main_window);
                SDL_Quit();

                exit(0);
            }

            if (event.type == SDL_WINDOWEVENT && event.window.event == SDL_WINDOWEVENT_CLOSE && event.window.windowID == SDL_GetWindowID(m_main_window))
            {
                ImGui_ImplSDLRenderer2_Shutdown();
                ImGui_ImplSDL2_Shutdown();
                ImGui::DestroyContext();

                SDL_DestroyRenderer(m_main_renderer);
                SDL_DestroyWindow(m_main_window);
                SDL_Quit();

                exit(0);
            }
        }

        ImGui_ImplSDLRenderer2_NewFrame();
        ImGui_ImplSDL2_NewFrame();
        ImGui::NewFrame();

        DrawLongitudinalGeneralInformation();
        DrawLateralGeneralInformation();

        DrawLongitudinalAlgorithmWindow();
        DrawLateralAlgorithmWindow();

        DrawCameraWindow();
        DrawConsoleWindow();
        DrawSimulationInfoWindow();
        DrawControlPanelWindow();

        ImGui::Render();
        SDL_RenderSetScale(m_main_renderer, io->DisplayFramebufferScale.x, io->DisplayFramebufferScale.y);
        SDL_SetRenderDrawColor(m_main_renderer, 0, 0, 0, 255);
        SDL_RenderClear(m_main_renderer);

        DrawSensorWindow();
        ImGui_ImplSDLRenderer2_RenderDrawData(ImGui::GetDrawData());

        SDL_RenderPresent(m_main_renderer);
    }

    /// @brief Initializes the High Level Driving plugin
    void InitHighLevelDriving()
    {
        m_driving_config.driver_id = "high_level_driving";
        m_driving_config.activate = true;
        m_driving_config.engage_mode.m_longitudinal.m_enabled = true;
        m_driving_config.engage_mode.m_longitudinal.m_modifiers.m_use_accel_decel = true;
        m_driving_config.engage_mode.m_lateral.m_enabled = true;
        m_driving_config.engage_mode.m_lateral.m_modifiers.m_use_steering_wheel_angle_req = true;
        m_high_level_driving = std::make_unique<aim::sim::high_level_driving::interface::HighLevelDrivingProxy>(*m_ego, "high_level_driving", m_driving_config);
        m_high_level_driving->EngageMode(m_driving_config.engage_mode);
    }

    /// @brief Initializes the GUI
    void InitGui()
    {
        SDL_Init(SDL_INIT_VIDEO);

        SDL_WindowFlags window_flags = (static_cast<SDL_WindowFlags>(SDL_WINDOW_ALLOW_HIGHDPI));
        m_main_window = SDL_CreateWindow("My Driver Client", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, 1280, 720, window_flags);
        if (m_main_window == nullptr)
        {
            printf("Error: SDL_CreateWindow(): %s\n", SDL_GetError());
        }
        m_main_renderer = SDL_CreateRenderer(m_main_window, -1, SDL_RENDERER_SOFTWARE);
        if (m_main_renderer == nullptr)
        {
            SDL_Log("Error creating SDL_Renderer!");
        }

        // Setup Dear ImGui context
        IMGUI_CHECKVERSION();
        ImGui::CreateContext();
        ImGui::StyleColorsDark();

        // Setup Platform/Renderer backends
        ImGui_ImplSDL2_InitForSDLRenderer(m_main_window, m_main_renderer);
        ImGui_ImplSDLRenderer2_Init(m_main_renderer);

        io = &ImGui::GetIO();
        m_keyboard_state = SDL_GetKeyboardState(NULL);
    }

    /// @brief Adds the ego vehicle to the driving algorithms
    void AddEgoToDrivingAlgorithms()
    {
        auto ego_names = m_simulation->GetEgoVehicles();
        if (!ego_names.empty())
        {
            m_ego = std::make_unique<aim::sim::ego_vehicle::interface::EgoVehicleProxy>(*m_simulation, *ego_names.begin());
            m_driving_algorithms.first->SetEgoVehicle(m_ego.get());
            m_driving_algorithms.second->SetEgoVehicle(m_ego.get());
        }
    }

    /// @brief Adds the viewport camera
    void AddViewportCamera()
    {
        m_viewport_camera = std::make_unique<aim::sim::viewport_camera::interface::ViewportCameraProxy>(
            *m_ego, "viewport_camera", [&](auto msg) { m_actual_image = std::make_shared<decltype(msg)>(std::move(msg)); });
    }

    /// @brief Draws the longitidunal algorithm's general information
    void DrawLongitudinalGeneralInformation()
    {
        auto acc_algorithm = dynamic_cast<MyACCAlgorithm*>(m_driving_algorithms.second);
        auto pid_cruise_control_algorithm = dynamic_cast<MyPIDCruiseControlAlgorithm*>(m_driving_algorithms.second);

        if (acc_algorithm || pid_cruise_control_algorithm)
        {
            float vehicle_speed = (acc_algorithm) ? acc_algorithm->GetVehicleSpeed() : pid_cruise_control_algorithm->GetVehicleSpeed();
            float pedal_position = (acc_algorithm) ? acc_algorithm->GetPedalPosition() : pid_cruise_control_algorithm->GetPedalPosition();

            ImGui::SetNextWindowPos(ImVec2(0.0f, 0.0f), ImGuiCond_Once);
            ImGui::SetNextWindowSize(ImVec2(1280.0f, 50.0f), ImGuiCond_Once);
            ImGui::SetNextWindowCollapsed(false, ImGuiCond_Once);
            ImGui::Begin("General information");

            ImGui::Text("Current speed: %.2f m/s", vehicle_speed);
            ImGui::SameLine(0.0f, 140.0f);
            if (pedal_position > 0)
            {
                ImGui::Text("Pedal position:  %.2f", pedal_position);
            }
            else
            {
                ImGui::Text("Pedal position: %.2f", pedal_position);
            }
        }
    }

    /// @brief Draws the lateral algorithm's general information
    void DrawLateralGeneralInformation()
    {
        auto lane_change_algorithm = dynamic_cast<MyLaneChangeAlgorithm*>(m_driving_algorithms.first);
        auto lane_keeping_algorithm = dynamic_cast<MyLaneKeepingAlgorithm*>(m_driving_algorithms.first);
        auto pd_lane_keeping_algorithm = dynamic_cast<MyPDLaneKeepingAlgorithm*>(m_driving_algorithms.first);

        if (lane_change_algorithm || lane_keeping_algorithm || pd_lane_keeping_algorithm)
        {
            float steering_angle = 0.0f;
            if (lane_change_algorithm)
            {
                steering_angle = lane_change_algorithm->GetSteeringAngle();
            }
            else if (lane_keeping_algorithm)
            {
                steering_angle = lane_keeping_algorithm->GetSteeringAngle();
            }
            else if (pd_lane_keeping_algorithm)
            {
                steering_angle = pd_lane_keeping_algorithm->GetSteeringAngle();
            }

            ImGui::SameLine(0.0f, 140.0f);
            if (steering_angle > 0)
            {
                ImGui::Text("Steering wheel angle:  %.2f°", steering_angle);
            }
            else
            {
                ImGui::Text("Steering wheel angle: %.2f°", steering_angle);
            }

            ImGui::SameLine(0.0f, 140.0f);
            ImGui::Text("Application average %.3f ms/frame (%.1f FPS)", 1000.0f / io->Framerate, io->Framerate);

            ImGui::End();
        }
    }

    ///@brief Draws the longitudinal algorithm window
    void DrawLongitudinalAlgorithmWindow()
    {
        auto acc_algorithm = dynamic_cast<MyACCAlgorithm*>(m_driving_algorithms.second);
        auto pid_cruise_control_algorithm = dynamic_cast<MyPIDCruiseControlAlgorithm*>(m_driving_algorithms.second);

        ImGui::SetNextWindowPos(ImVec2(0.0f, 50.0f), ImGuiCond_Once);
        ImGui::SetNextWindowSize(ImVec2(300.0f, 345.0f), ImGuiCond_Once);
        ImGui::SetNextWindowCollapsed((false), ImGuiCond_Once);

        if (acc_algorithm)
        {
            DrawACCAlgorithmWindow(acc_algorithm);
        }
        else if (pid_cruise_control_algorithm)
        {
            DrawPIDCruiseControlWindow(pid_cruise_control_algorithm);
        }
    }

    /// @brief Draws the ACC algorithm window
    void DrawACCAlgorithmWindow(MyACCAlgorithm* acc_algorithm)
    {
        ImGui::Begin("Longitudinal algorithm");

        ImGui::Text("ACC Algorithm");

        char pedal_overlay[32];
        char speed_overlay[32];
        std::snprintf(pedal_overlay, sizeof(pedal_overlay), "Pedal position: %.2f", acc_algorithm->GetPedalPosition());
        std::snprintf(speed_overlay, sizeof(speed_overlay), "Current Speed: %.2f m/s", acc_algorithm->GetVehicleSpeed());

        acc_algorithm->UpdatePedalAndSpeedValues();

        ImGui::PlotLines(
            "Acceleration", acc_algorithm->GetPedalValues(), DrivingAlgorithm::m_visualization_arr_size, acc_algorithm->GetValuesOffset(), pedal_overlay, -1.0f,
            1.0f, ImVec2(0, 100));
        ImGui::Separator();
        ImGui::PlotLines(
            "Actual speed", acc_algorithm->GetSpeedValues(), DrivingAlgorithm::m_visualization_arr_size, acc_algorithm->GetValuesOffset(), speed_overlay, 0.0f,
            40.0f, ImVec2(0, 100));
        ImGui::Separator();
        if (acc_algorithm->GetCurrentTimeGap().has_value())
        {
            ImGui::Text("Time gap from the lead car: %.2f s", acc_algorithm->GetCurrentTimeGap().value());
        }
        else
        {
            ImGui::Text("Time gap from the lead car: N/A");
        }

        ImGui::Separator();
        ImGui::Text("Target time gap: %.2f s", acc_algorithm->GetTargetTimeGap());
        ImGui::Separator();
        if (acc_algorithm->GetDistanceFromLeadCar().has_value())
        {
            ImGui::Text("Distance from ego and lead car: %.2f m", acc_algorithm->GetDistanceFromLeadCar().value());
        }
        else
        {
            ImGui::Text("Distance from ego and lead car: N/A");
        }

        ImGui::Separator();
        ImGui::Text("PID Output: %.2f", acc_algorithm->GetPIDOutput());

        ImGui::End();
    }

    /// @brief Draws the Cruise Control algorithm window
    void DrawPIDCruiseControlWindow(MyPIDCruiseControlAlgorithm* pid_cruise_control_algorithm)
    {
        ImGui::Begin("Longitudinal algorithm");

        ImGui::Text("PID Cruise Control Algorithm");

        char pedal_overlay[32];
        char speed_overlay[32];
        std::snprintf(pedal_overlay, sizeof(pedal_overlay), "Pedal position: %.2f", pid_cruise_control_algorithm->GetPedalPosition());
        std::snprintf(speed_overlay, sizeof(speed_overlay), "Current Speed: %.2f m/s", pid_cruise_control_algorithm->GetVehicleSpeed());

        pid_cruise_control_algorithm->UpdatePedalAndSpeedValues();

        ImGui::PlotLines(
            "Acceleration", pid_cruise_control_algorithm->GetPedalValues(), DrivingAlgorithm::m_visualization_arr_size,
            pid_cruise_control_algorithm->GetValuesOffset(), pedal_overlay, -1.0f, 1.0f, ImVec2(0, 90));
        ImGui::Separator();
        ImGui::PlotLines(
            "Actual speed", pid_cruise_control_algorithm->GetSpeedValues(), DrivingAlgorithm::m_visualization_arr_size,
            pid_cruise_control_algorithm->GetValuesOffset(), speed_overlay, 0.0f, 40.0f, ImVec2(0, 90));

        ImGui::Text("Target speed: %.2f m/s", pid_cruise_control_algorithm->GetTargetSpeed());
        ImGui::Separator();
        ImGui::Text(
            "Difference between\n"
            "actual and target speed: %.2f m/s",
            pid_cruise_control_algorithm->GetVehicleSpeed() - pid_cruise_control_algorithm->GetTargetSpeed());
        ImGui::Separator();
        ImGui::Text("PID Output: %.2f", pid_cruise_control_algorithm->GetPIDOutput());

        ImGui::End();
    }

    /// @brief Draws the lateral algorithm window
    void DrawLateralAlgorithmWindow()
    {
        auto lane_change_algorithm = dynamic_cast<MyLaneChangeAlgorithm*>(m_driving_algorithms.first);
        auto lane_keeping_algorithm = dynamic_cast<MyLaneKeepingAlgorithm*>(m_driving_algorithms.first);
        auto pd_lane_keeping_algorithm = dynamic_cast<MyPDLaneKeepingAlgorithm*>(m_driving_algorithms.first);

        ImGui::SetNextWindowPos(ImVec2(0.0f, 395.0f), ImGuiCond_Once);
        ImGui::SetNextWindowSize(ImVec2(300.0f, 325.0f), ImGuiCond_Once);
        ImGui::SetNextWindowCollapsed(false, ImGuiCond_Once);

        if (lane_change_algorithm)
        {
            DrawLaneChangeWindow(lane_change_algorithm);
        }
        else if (lane_keeping_algorithm)
        {
            DrawLaneKeepingWindow(lane_keeping_algorithm);
        }
        else if (pd_lane_keeping_algorithm)
        {
            DrawPDLaneKeepingWindow(pd_lane_keeping_algorithm);
        }
    }

    /// @brief Draws the lane change algorithm window
    void DrawLaneChangeWindow(MyLaneChangeAlgorithm* lane_change_algorithm)
    {
        ImGui::Begin("Lateral algorithm");

        ImGui::Text("Lane Change Algorithm");

        char steering_angle_overlay[32];
        std::snprintf(steering_angle_overlay, sizeof(steering_angle_overlay), "Steering angle: %.2f°", lane_change_algorithm->GetSteeringAngle());

        lane_change_algorithm->UpdateSteeringAngleValues();

        ImGui::PlotLines(
            "Wheel angle", lane_change_algorithm->GetSteeringAngleValues(), DrivingAlgorithm::m_visualization_arr_size,
            lane_change_algorithm->GetValuesOffset(), steering_angle_overlay, -45.0f, 45.0f, ImVec2(0, 90));
        ImGui::Separator();
        ImGui::Text("Time gap between ego and lead car");
        if (lane_change_algorithm->GetTimeGapFromLeadCarLeft().has_value())
        {
            ImGui::Text("on the left lane: %.2f s", lane_change_algorithm->GetTimeGapFromLeadCarLeft().value());
        }
        else
        {
            ImGui::Text("on the left lane: N/A");
        }

        if (lane_change_algorithm->GetTimeGapFromLeadCarRight().has_value())
        {
            ImGui::Text("on the right lane: %.2f s", lane_change_algorithm->GetTimeGapFromLeadCarRight().value());
        }
        else
        {
            ImGui::Text("on the right lane: N/A");
        }

        ImGui::Separator();
        ImGui::Text("Time gap between ego and trailing car\n");
        if (lane_change_algorithm->GetTimeGapFromTrailingCarLeft().has_value())
        {
            ImGui::Text("on the left lane: %.2f s", lane_change_algorithm->GetTimeGapFromTrailingCarLeft().value());
        }
        else
        {
            ImGui::Text("on the left lane: N/A");
        }

        if (lane_change_algorithm->GetTimeGapFromTrailingCarRight().has_value())
        {
            ImGui::Text("on the right lane: %.2f s", lane_change_algorithm->GetTimeGapFromTrailingCarRight().value());
        }
        else
        {
            ImGui::Text("on the right lane: N/A");
        }

        ImGui::Separator();
        ImGui::Text("Distance from left lane mark: %.2f m", lane_change_algorithm->GetDistanceFromLeftLaneMark());
        ImGui::Text("Distance from right lane mark: %.2f m", lane_change_algorithm->GetDistanceFromRightLaneMark());
        ImGui::Separator();
        ImGui::Text("PID Output: %.2f", lane_change_algorithm->GetPIDOutput());

        ImGui::End();
    }

    /// @brief Draws the lane keeping algorithm window
    void DrawLaneKeepingWindow(MyLaneKeepingAlgorithm* lane_keeping_algorithm)
    {
        ImGui::Begin("Lateral algorithm");

        ImGui::Text("Lane Keeping Algorithm");

        char steering_angle_overlay[32];
        std::snprintf(steering_angle_overlay, sizeof(steering_angle_overlay), "Steering angle: %.2f°", lane_keeping_algorithm->GetSteeringAngle());

        lane_keeping_algorithm->UpdateSteeringAngleValues();

        ImGui::PlotLines(
            "Wheel angle", lane_keeping_algorithm->GetSteeringAngleValues(), DrivingAlgorithm::m_visualization_arr_size,
            lane_keeping_algorithm->GetValuesOffset(), steering_angle_overlay, -45.0f, 45.0f, ImVec2(0, 90));
        ImGui::Separator();
        ImGui::Text("Steering Function Output: %.2f", lane_keeping_algorithm->GetSteeringFunctionOutput());
        ImGui::Separator();
        ImGui::Text("Lane Mark Ratio: %.2f", lane_keeping_algorithm->GetLaneMarkRatio());
        ImGui::Separator();
        ImGui::Text("Distance from left lane mark: %.2f m", lane_keeping_algorithm->GetDistanceFromLeftLaneMark());
        ImGui::Separator();
        ImGui::Text("Distance from right lane mark: %.2f m", lane_keeping_algorithm->GetDistanceFromRightLaneMark());

        ImGui::End();
    }

    /// @brief Draws the PD Lane Keeping algorithm window
    void DrawPDLaneKeepingWindow(MyPDLaneKeepingAlgorithm* pd_lane_keeping_algorithm)
    {
        ImGui::Begin("Lateral algorithm");

        ImGui::Text("PD Lane Keeping Algorithm");

        char steering_angle_overlay[32];
        std::snprintf(steering_angle_overlay, sizeof(steering_angle_overlay), "Steering angle: %.2f°", pd_lane_keeping_algorithm->GetSteeringAngle());

        pd_lane_keeping_algorithm->UpdateSteeringAngleValues();

        ImGui::PlotLines(
            "Wheel angle", pd_lane_keeping_algorithm->GetSteeringAngleValues(), DrivingAlgorithm::m_visualization_arr_size,
            pd_lane_keeping_algorithm->GetValuesOffset(), steering_angle_overlay, -45.0f, 45.0f, ImVec2(0, 90));
        ImGui::Separator();
        ImGui::Text("Distance from left lane mark: %.2f m", pd_lane_keeping_algorithm->GetDistanceFromLeftLaneMark());
        ImGui::Separator();
        ImGui::Text("Distance from right lane mark: %.2f m", pd_lane_keeping_algorithm->GetDistanceFromRightLaneMark());
        ImGui::Separator();
        ImGui::Text("PD Output: %.2f", pd_lane_keeping_algorithm->GetPDOuput());

        ImGui::End();
    }

    /// @brief Draws the viewport camera window
    void DrawCameraWindow()
    {
        if (!m_actual_image)
        {
            return;
        }
        aim::sim::resources::camera::interface::ColorImage& image = *(m_actual_image->m_color_image);

        if (m_render_texture == nullptr)
        {
            m_render_texture = SDL_CreateTexture(m_main_renderer, SDL_PIXELFORMAT_ABGR8888, SDL_TEXTUREACCESS_STREAMING, image.m_width, image.m_height);
        }
        auto img_buffer = image.m_data.data();
        if (image.m_image_type == aim::sim::resources::camera::interface::ImageType::ColorRGBA)
        {
            SDL_UpdateTexture(m_render_texture, NULL, image.m_data.data(), image.m_width * 4);
        }
        else if (image.m_image_type == aim::sim::resources::camera::interface::ImageType::ColorRGB)
        {
            std::vector<uint8_t> buffer(image.m_width * image.m_height * 4);
            int counter = 0;
            for (uint32_t y = 0; y < image.m_height; ++y)
            {
                int i = y * image.m_width * 4;
                for (uint32_t x = 0; x < image.m_width; ++x)
                {
                    buffer[i + 0] = img_buffer[counter + 0];
                    buffer[i + 1] = img_buffer[counter + 1];
                    buffer[i + 2] = img_buffer[counter + 2];
                    buffer[i + 3] = 255;
                    counter += 3;
                    i += 4;
                }
            }
            SDL_UpdateTexture(m_render_texture, NULL, buffer.data(), image.m_width * 4);
        }

        ImGui::SetNextWindowPos(ImVec2(300.0f, 50.0f), ImGuiCond_Once);
        ImGui::SetNextWindowSize(ImVec2(640.0f, 400.0f), ImGuiCond_Once);
        ImGui::SetNextWindowCollapsed((false), ImGuiCond_Once);
        ImGui::Begin("Viewport Camera");
        ImGui::Image(static_cast<void*>(m_render_texture), ImVec2(static_cast<float>(image.m_width), static_cast<float>(image.m_height)));


        ImGui::End();
    }

    /// @brief Draws the ImGui debug console window
    void DrawConsoleWindow()
    {
        ImGui::SetNextWindowPos(ImVec2(300.0f, 500.0f), ImGuiCond_Once);
        ImGui::SetNextWindowSize(ImVec2(640.0f, 220.0f), ImGuiCond_Once);
        ImGui::SetNextWindowCollapsed((false), ImGuiCond_Once);
        ImGui::Begin("Debug console");

        log.DrawLog();

        ImGui::End();
    }

    /// @brief Draws the simulation info window
    void DrawSimulationInfoWindow()
    {
        ImGui::SetNextWindowPos(ImVec2(300.0f, 450.0f), ImGuiCond_Once);
        ImGui::SetNextWindowSize(ImVec2(640.0f, 50.0f), ImGuiCond_Once);
        ImGui::SetNextWindowCollapsed(false, ImGuiCond_Once);
        ImGui::Begin("Simulation info");

        ImGui::Text("Time elapsed since the simulation started: %.2f s, frame count: %d", ImGui::GetTime(), ImGui::GetFrameCount());

        ImGui::End();
    }

    /// @brief Draws the sensor window
    void DrawControlPanelWindow()
    {
        float last_sensor_window_scale = m_sensor_window_scale;

        ImGui::SetNextWindowPos(ImVec2(940.0f, 440.0f), ImGuiCond_Once);
        ImGui::SetNextWindowSize(ImVec2(340.0f, 280.0f), ImGuiCond_Once);
        ImGui::SetNextWindowCollapsed(false, ImGuiCond_Once);
        ImGui::Begin("Control Panel");

        ImGui::PushItemWidth(ImGui::GetWindowWidth() * 0.25f);
        if (ImGui::DragFloat("sensor window scale", &m_sensor_window_scale, 0.01f, 5.0f, 10.0f, "%.2f"))
        {
            float delta = last_sensor_window_scale - m_sensor_window_scale;
            m_viewport_camera->ChangeDistanceRatio(delta * 0.1f);
        }
        ImGui::PopItemWidth();

        ImGui::SameLine();
        if (ImGui::Checkbox("top view", &m_use_birds_eye_view))
        {
            m_viewport_camera->ResetToDefault();
            m_sensor_window_scale = 6.0f;

            if (m_use_birds_eye_view)
            {
                m_viewport_camera->RotateCamera(0, 70, 0);
                m_viewport_camera->ChangeDistanceRatio(0.80f);
            }
        }

        ImGui::SetNextItemOpen(1, ImGuiCond_Once);
        if (ImGui::TreeNode("Longitudinal Control"))
        {
            DrawLongitudinalControlPanel();
            ImGui::TreePop();
        }
        ImGui::SetNextItemOpen(1, ImGuiCond_Once);
        if (ImGui::TreeNode("Lateral Control"))
        {
            DrawLateralControlPanel();
            ImGui::TreePop();
        }
    }

    /// @brief Draws the longitudinal control panel
    void DrawLongitudinalControlPanel()
    {
        auto acc_algorithm = dynamic_cast<MyACCAlgorithm*>(m_driving_algorithms.second);
        auto pid_cruise_control_algorithm = dynamic_cast<MyPIDCruiseControlAlgorithm*>(m_driving_algorithms.second);

        if (acc_algorithm)
        {
            DrawACCControlPanel(acc_algorithm);
        }
        else if (pid_cruise_control_algorithm)
        {
            DrawCruiseControlPanel(pid_cruise_control_algorithm);
        }
    }

    /// @brief Draws the ACC control panel
    void DrawACCControlPanel(MyACCAlgorithm* acc_algorithm)
    {
        ImGui::Text("ACC Algorithm");
        ImGui::Separator();

        ImGui::PushItemWidth(ImGui::GetWindowWidth() * 0.3f);
        if (ImGui::InputFloat("safety distance seconds [s]", &acc_algorithm->m_safety_distance_seconds, 0.25f, 1.0f, "%.2f"))
        {
            acc_algorithm->m_safety_distance_seconds = std::clamp(acc_algorithm->m_safety_distance_seconds, 0.0f, FLT_MAX);
            log.AddLog(
                "[%05d] %.1f - Safety distance set to %.2f seconds\n", ImGui::GetFrameCount(), ImGui::GetTime(), acc_algorithm->m_safety_distance_seconds);
        }

        if (ImGui::InputFloat("speed limit [m/s]", &acc_algorithm->m_speed_limit, 1.0f, 3.0f, "%.2f"))
        {
            acc_algorithm->m_speed_limit = std::clamp(acc_algorithm->m_speed_limit, 0.0f, FLT_MAX);
            log.AddLog("[%05d] %1.f - Speed limit set to %.2f m/s\n", ImGui::GetFrameCount(), ImGui::GetTime(), acc_algorithm->m_speed_limit);
        }
        ImGui::DragFloat("proportional gain", &acc_algorithm->m_proportional_gain, 0.001f, 0.0f, 5.0f, "%.5f", ImGuiSliderFlags_Logarithmic);
        ImGui::DragFloat("integral gain", &acc_algorithm->m_integral_gain, 0.001f, 0.0f, 2.0f, "%.5f", ImGuiSliderFlags_Logarithmic);
        ImGui::DragFloat("derivative gain", &acc_algorithm->m_derivative_gain, 0.001f, 0.0f, 2.0f, "%.5f", ImGuiSliderFlags_Logarithmic);
        ImGui::PopItemWidth();
    }

    /// @brief Draws the Cruise Control control panel
    void DrawCruiseControlPanel(MyPIDCruiseControlAlgorithm* pid_cruise_control_algorithm)
    {
        ImGui::Text("PID Cruise Control Algorithm");
        ImGui::Separator();

        ImGui::PushItemWidth(ImGui::GetWindowWidth() * 0.5f);
        if (ImGui::InputFloat("target speed [m/s]", &pid_cruise_control_algorithm->m_target_speed, 1.0f, 3.0f, "%.2f"))
        {
            pid_cruise_control_algorithm->ResetIntegral();
            pid_cruise_control_algorithm->m_target_speed = std::clamp(pid_cruise_control_algorithm->m_target_speed, 0.0f, FLT_MAX);
            log.AddLog("[%05d] %.1f - Target speed set to %.2f m/s\n", ImGui::GetFrameCount(), ImGui::GetTime(), pid_cruise_control_algorithm->m_target_speed);
        }
        ImGui::DragFloat("proportional gain", &pid_cruise_control_algorithm->m_proportional_gain, 0.001f, 0.0f, 10.0f, "%.5f", ImGuiSliderFlags_Logarithmic);
        ImGui::DragFloat("integral gain", &pid_cruise_control_algorithm->m_integral_gain, 0.001f, 0.0f, 2.0f, "%.5f", ImGuiSliderFlags_Logarithmic);
        ImGui::DragFloat("derivative gain", &pid_cruise_control_algorithm->m_derivative_gain, 0.001f, 0.0f, 2.0f, "%.5f", ImGuiSliderFlags_Logarithmic);
        ImGui::PopItemWidth();
    }

    /// @brief Draws the lateral algorithm control panel
    void DrawLateralControlPanel()
    {
        auto lane_change_algorithm = dynamic_cast<MyLaneChangeAlgorithm*>(m_driving_algorithms.first);
        auto pd_lane_keeping_algorithm = dynamic_cast<MyPDLaneKeepingAlgorithm*>(m_driving_algorithms.first);

        if (lane_change_algorithm)
        {
            DrawLaneChangeControlPanel(lane_change_algorithm);
        }
        else if (pd_lane_keeping_algorithm)
        {
            DrawPDLaneKeepingControlPanel(pd_lane_keeping_algorithm);
        }

        ImGui::End();
    }

    /// @brief Draws the lane change control panel
    void DrawLaneChangeControlPanel(MyLaneChangeAlgorithm* lane_change_algorithm)
    {
        ImGui::Text("Lane Change Algorithm");
        ImGui::Separator();

        ImGui::PushItemWidth(ImGui::GetWindowWidth() * 0.3f);
        if (ImGui::InputFloat("safety distance seconds [s]", &lane_change_algorithm->m_safety_distance_seconds, 0.25f, 1.0f, "%.2f"))
        {
            lane_change_algorithm->m_safety_distance_seconds = std::clamp(lane_change_algorithm->m_safety_distance_seconds, 0.0f, FLT_MAX);
            log.AddLog(
                "[%05d] %.1f - Safety distance set to %.2f seconds\n", ImGui::GetFrameCount(), ImGui::GetTime(),
                lane_change_algorithm->m_safety_distance_seconds);
        }
        ImGui::DragFloat("proportional gain", &lane_change_algorithm->m_proportional_gain, 0.1f, 0.0f, 100.0f, "%.5f");
        ImGui::DragFloat("integral gain", &lane_change_algorithm->m_integral_gain, 0.001f, 0.0f, 2.0f, "%.5f", ImGuiSliderFlags_Logarithmic);
        ImGui::DragFloat("derivative gain", &lane_change_algorithm->m_derivative_gain, 0.001f, 0.0f, 2.0f, "%.5f", ImGuiSliderFlags_Logarithmic);
        if (ImGui::Button("<", ImVec2(ImGui::GetWindowWidth() * 0.3f, 0.0f)))
        {
            lane_change_algorithm->InitiateLeftChange();
            log.AddLog("[%05d] %.1f - Lane change to the left initiated!\n", ImGui::GetFrameCount(), ImGui::GetTime());
        }
        ImGui::SameLine();
        if (ImGui::Button(">", ImVec2(ImGui::GetWindowWidth() * 0.3f, 0.0f)))
        {
            lane_change_algorithm->InitiateRightChange();
            log.AddLog("[%05d] %.1f - Lane change to the right initiated!\n", ImGui::GetFrameCount(), ImGui::GetTime());
        }
        ImGui::PopItemWidth();
    }

    /// @brief Draws the PD Lane Keeping control panel
    void DrawPDLaneKeepingControlPanel(MyPDLaneKeepingAlgorithm* pd_lane_keeping_algorithm)
    {
        ImGui::Text("PD Lane Keeping Algorithm");
        ImGui::Separator();

        ImGui::PushItemWidth(ImGui::GetWindowWidth() * 0.3f);
        ImGui::DragFloat("proportional gain", &pd_lane_keeping_algorithm->m_proportional_gain, 0.1f, 0.0f, 100.0f, "%.5f");
        ImGui::DragFloat("derivative gain", &pd_lane_keeping_algorithm->m_derivative_gain, 0.001f, 0.0f, 2.0f, "%.5f", ImGuiSliderFlags_Logarithmic);
        ImGui::PopItemWidth();
    }

    /// @brief Draws the sensor window
    void DrawSensorWindow()
    {
        glm::vec2 sensor_window_center{ 1100, 260 };

        auto acc_algorithm = dynamic_cast<MyACCAlgorithm*>(m_driving_algorithms.second);
        auto pid_cruise_control_algorithm = dynamic_cast<MyPIDCruiseControlAlgorithm*>(m_driving_algorithms.second);
        auto osi_ground_truth_message =
            acc_algorithm == nullptr ? pid_cruise_control_algorithm->osi_ground_truth_message : acc_algorithm->osi_ground_truth_message;

        aim::sim::api::float3 ego_position{ 0.0f };
        float ego_yaw{ 0.0f };

        for (const auto& moving_object : osi_ground_truth_message->m_moving_objects)
        {
            if (moving_object.m_id == osi_ground_truth_message->m_host_vehicle_id)
            {
                ego_position = moving_object.m_base.m_position;
                ego_yaw = moving_object.m_base.m_orientation.yaw;
                break;
            }
        }

        for (const auto& moving_object : osi_ground_truth_message->m_moving_objects)
        {
            aim::sim::api::float3 relative_position = moving_object.m_base.m_position - ego_position;

            // Calculate relative position in body coordinate system
            float cos_yaw_ego = cos(ego_yaw);
            float sin_yaw_ego = sin(ego_yaw);
            glm::vec2 relative_position_body;
            relative_position_body.x = relative_position.x * cos_yaw_ego + relative_position.y * sin_yaw_ego;
            relative_position_body.y = -relative_position.x * sin_yaw_ego + relative_position.y * cos_yaw_ego;

            glm::vec2 body_position(relative_position_body.x, relative_position_body.y);

            glm::vec2 center = OrthoProject(sensor_window_center, m_sensor_window_scale, body_position);
            SDL_Point center_point = { int(center.x), int(center.y) };

            DrawPointsWithRadiusAndColor(&center_point, 1, 1, 100, 255, 255, SDL_ALPHA_OPAQUE);

            float cos_yaw = cos(moving_object.m_base.m_orientation.yaw - ego_yaw);
            float sin_yaw = sin(moving_object.m_base.m_orientation.yaw - ego_yaw);

            glm::mat2 rot(cos_yaw, sin_yaw, -sin_yaw, cos_yaw);

            const glm::vec2 corners[] = { glm::vec2{ 0.5f, 0.5f }, glm::vec2{ -0.5f, 0.5f }, glm::vec2{ -0.5f, -0.5f }, glm::vec2{ 0.5f, -0.5f },
                                          glm::vec2{ 0.5f, 0.5f } };

            std::vector<SDL_Point> points;

            for (int i = 0; i < 5; i++)
            {
                glm::vec2 point = OrthoProject(
                    sensor_window_center, m_sensor_window_scale,
                    body_position + rot * glm::vec2{ moving_object.m_base.m_dimension.x * corners[i].x, moving_object.m_base.m_dimension.y * corners[i].y });
                points.push_back({ int(point.x), int(point.y) });
            }

            // Draw exo vehicles yellow and the lead vehicle red
            SDL_Color color;
            if (moving_object.m_id == osi_ground_truth_message->m_host_vehicle_id)
            {
                color = SDL_Color{ 0, 255, 0, 255 };
            }
            else
            {
                color = SDL_Color{ 230, 240, 30, 255 };
            }

            if (acc_algorithm && moving_object.m_id == acc_algorithm->GetLeadCarId())
            {
                color = SDL_Color{ 240, 30, 30, 255 };
            }

            SDL_SetRenderDrawColor(m_main_renderer, color.r, color.g, color.b, color.a);
            SDL_RenderDrawLines(m_main_renderer, points.data(), 5);
        }
    }

    /// @brief Projects a point to the sensor window
    /// @param fusion_center Center of the sensor window
    /// @param fusion_scale Scale of the sensor window
    /// @param point Point to project
    /// @return Projected point
    glm::vec2 OrthoProject(const glm::vec2& fusion_center, float fusion_scale, const glm::vec2& point) const
    {
        return glm::vec2(-point.y, -point.x) * fusion_scale + fusion_center;
    }

    /// @brief Draws a point with a given radius and color
    /// @param points Points to draw
    /// @param number_of_points Number of points to draw
    /// @param radius Radius of the point
    /// @param r Red color component
    /// @param g Green color component
    /// @param b Blue color component
    /// @param a Alpha color component
    void DrawPointsWithRadiusAndColor(SDL_Point* points, int number_of_points, int radius, int r, int g, int b, int a)
    {
        SDL_SetRenderDrawColor(m_main_renderer, r, g, b, a);
        for (auto tmp = 0; tmp != number_of_points; ++tmp)
        {
            DrawPointWithRadius(points + tmp, radius);
        }
    }

    /// @brief Draws a point with a given radius
    /// @param point Point to draw
    /// @param radius Radius of the point
    void DrawPointWithRadius(SDL_Point* point, int radius)
    {
        SDL_Rect rect{ point->x - radius, point->y - radius, radius * 2, radius * 2 };
        SDL_RenderFillRect(m_main_renderer, &rect);
    }

    /// @brief Draws a line with a given color
    /// @param x0 Start x coordinate
    /// @param y0 Start y coordinate
    /// @param x1 End x coordinate
    /// @param y1 End y coordinate
    /// @param r Red color component
    /// @param g Green color component
    /// @param b Blue color component
    /// @param a Alpha color component
    void DrawLineWithColor(int x0, int y0, int x1, int y1, int r, int g, int b, int a)
    {
        SDL_SetRenderDrawColor(m_main_renderer, r, g, b, a);
        const SDL_Point points[2] = { { x0, y0 }, { x1, y1 } };
        SDL_RenderDrawLines(m_main_renderer, points, 2);
    }

    ///@brief Checks if the given driving algorithms are a valid combination
    /// @param lateral_algorithm Lateral driving algorithm
    /// @param longitudinal_algorithm Longitudinal driving algorithm
    /// @return True if the combination is valid, false otherwise
    bool IsValidCombination(DrivingAlgorithm* lateral_algorithm, DrivingAlgorithm* longitudinal_algorithm)
    {
        auto lane_change_algorithm = dynamic_cast<MyLaneChangeAlgorithm*>(lateral_algorithm);
        auto lane_keeping_algorithm = dynamic_cast<MyLaneKeepingAlgorithm*>(lateral_algorithm);
        auto pd_lane_keeping_algorithm = dynamic_cast<MyPDLaneKeepingAlgorithm*>(lateral_algorithm);
        auto acc_algorithm = dynamic_cast<MyACCAlgorithm*>(longitudinal_algorithm);
        auto pid_cruise_control_algorithm = dynamic_cast<MyPIDCruiseControlAlgorithm*>(longitudinal_algorithm);

        return (acc_algorithm || pid_cruise_control_algorithm) && (lane_change_algorithm || lane_keeping_algorithm || pd_lane_keeping_algorithm);
    }

    std::pair<DrivingAlgorithm*, DrivingAlgorithm*>
        m_driving_algorithms;                                   ///< Driving algorithms to be used for lateral (first) and longitudinal (second) control
    std::pair<InitFunction, InitFunction> m_init_functions;     ///< Executed once in the DriverApplication's PreStart stage
    std::pair<DriveFunction, DriveFunction> m_drive_functions;  ///< Driving action to take in the DriverApplication's PreStep stage

    std::unique_ptr<aim::sim::high_level_driving::interface::HighLevelDrivingProxy>
        m_high_level_driving;                                          ///< High level driving plugin used to control the ego vehicle
    aim::sim::high_level_driving::interface::Config m_driving_config;  ///< Configuration for the High level driving plugin plugin

    std::unique_ptr<aim::sim::ego_vehicle::interface::EgoVehicleProxy> m_ego;  ///< Ego vehicle we are controlling

    std::unique_ptr<aim::sim::viewport_camera::interface::ViewportCameraProxy> m_viewport_camera;  ///< Viewport camera used to get images from the simulation
    std::shared_ptr<aim::sim::viewport_camera::interface::CameraMessage> m_actual_image;           ///< Camera nessage to be displayed

    SDL_Window* m_main_window = nullptr;      ///< SDL Window to display the GUI
    SDL_Renderer* m_main_renderer = nullptr;  ///< SDL Renderer to render the GUI
    SDL_Texture* m_render_texture = nullptr;  ///< Texture to render the camera image

    ImGuiIO* io;   ///< ImGui IO used to communicate most settings to ImGUI
    ImGuiLog log;  ///< Log for the debug console

    float m_sensor_window_scale{ 6.0f };  ///< Scale for the sensor panel
    bool m_use_birds_eye_view = false;    ///< Flag to enable birds eye view

    const Uint8* m_keyboard_state;  ///< Current keyboard state
};

/// @brief Parses the command line arguments and creates the driving algorithms
/// @param args Command line arguments
/// @param step_time Duration between simulation steps
/// @param lane_monitor Lane monitor
/// @return Pair of lateral and longitudinal driving algorithms
std::pair<std::unique_ptr<DrivingAlgorithm>, std::unique_ptr<DrivingAlgorithm>>
MakeAlgorithmContainer(std::vector<std::string>& args, aim::sim::time::Duration step_time, LaneMonitor* lane_monitor)
{
    AlgorithmCommandLineParser argparser;
    argparser.ParseCLI(args);

    std::string algorithm_type_lateral = argparser.algorithm_type_lateral.Get();
    std::string algorithm_type_longitudinal = argparser.algorithm_type_longitudinal.Get();

    std::map<std::string, std::function<std::unique_ptr<DrivingAlgorithm>()>> algorithm_factory = {
        { "acc",
          [&]()
          {
              return std::make_unique<MyACCAlgorithm>(
                  step_time, argparser.safety_distance_seconds.Get(), argparser.acc_default_spacing.Get(), argparser.acc_speed_limit.Get(), lane_monitor);
          } },
        { "cruise_control", [&]() { return std::make_unique<MyPIDCruiseControlAlgorithm>(step_time, argparser.cruise_control_target_speed.Get()); } },
        { "lane_keeping", [&]() { return std::make_unique<MyLaneKeepingAlgorithm>(); } },
        { "lane_change", [&]() { return std::make_unique<MyLaneChangeAlgorithm>(step_time, argparser.safety_distance_seconds.Get(), lane_monitor); } },
        { "pd_lane_keeping", [&]() { return std::make_unique<MyPDLaneKeepingAlgorithm>(step_time); } }
    };

    std::unique_ptr<DrivingAlgorithm> algorithm_lateral;
    std::unique_ptr<DrivingAlgorithm> algorithm_longitudinal;

    if (algorithm_factory.count(algorithm_type_lateral) > 0 && algorithm_factory.count(algorithm_type_longitudinal) > 0)
    {
        algorithm_lateral = algorithm_factory[algorithm_type_lateral]();
        algorithm_longitudinal = algorithm_factory[algorithm_type_longitudinal]();
    }
    else
    {
        throw std::runtime_error(
            R"(Invalid algorithm type! Possible algorithm_type values listed in "example_toolchain/clients/apps/my_driver/algorithms" folder)");
    }

    return std::make_pair(std::move(algorithm_lateral), std::move(algorithm_longitudinal));
}

int main(int argc, char** argv)
{
    std::cout << "Toolchain version: " << EXAMPLE_TOOLCHAIN_VERSION << std::endl;

    std::shared_ptr<AlgorithmDriverCommandLineParser> argparser = AlgorithmDriverCommandLineParser::ParseArgs(argc, argv);
    if (!argparser)
    {
        return 1;
    }

    std::vector<std::string> algorithm_args = aim::sim::StringToCliArgs(argparser->m_algorithm_args.Get());
    std::vector<std::string> driver_args = aim::sim::StringToCliArgs(argparser->m_driver_args.Get());

    MyDriverApplication driver(driver_args);

    LaneMonitor lane_monitor;
    auto algorithm_containers = MakeAlgorithmContainer(algorithm_args, driver.GetStepTime(), &lane_monitor);

    driver.RegisterAlgorithms(algorithm_containers);
    driver.SetDrivingAlgorithms(algorithm_containers);

    return driver.Run();
}
