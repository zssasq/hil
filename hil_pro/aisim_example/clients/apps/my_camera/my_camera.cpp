/*
Copyright 2025, AIMOTIVE

This software is aiMotive Kft ("AIMOTIVE") copyrighted materials, and your use is governed by the
express license under which they were provided to you ("License"), either under End User License Agreement,
or Software License Agreement for the use of aiSim as the case may be.
*/

#include "my_camera.h"

#include <iostream>
#include <file_utils.h>
#include <fstream>
#include <std_filesystem.h>
#include <typeinfo>

#include <aimotive/simulator/simulation/interface/real_time_simulation_proxy.h>
#include <aimotive/simulator/simulation/interface/stepped_simulation_proxy.h>


void MyCameraClient::Configurate()
{
    try
    {
        ConnectToSimulator();
        CreateSimulation();
        CreateScenario();
        CreateEgo();
        AddCameraSensorToEgo();

    } catch (const std::exception& e)
    {
        std::cerr << "Error during simulation configuration: " << e.what() << std::endl;
        abort();
    }
}

void MyCameraClient::AddCameraSensorToEgo()
{
    auto& cameraType = m_cmd_line->m_camera_type.Get();

    if (cameraType == "multi_message_camera")
    {
        AddMultiMessageCameraSensorToEgo();
    }
    else if (cameraType == "zero_copy_camera")
    {
        AddZeroCopyCameraSensorToEgo();
    }
    else if (cameraType == "simple_camera")
    {
        AddSimpleCameraSensorToEgo();
    }
    else if (cameraType == "async_camera")
    {
        AddAsyncCameraSensorToEgo();
    }
    else
    {
        std::cerr << "Unknown camera type: " << cameraType << std::endl;
        abort();
    }
}

void MyCameraClient::OnSimulationStatus(aim::sim::simulation::interface::Status& status)
{
    switch (status.m_state)
    {
        case aim::sim::simulation::interface::State::LOADING:
            std::cout << to_string(status.m_state) << "  progress:" << status.m_loading_percent << "%" << std::endl;
            break;
        case aim::sim::simulation::interface::State::CONFIG:
            std::cout << to_string(status.m_state) << " ready to start: " << status.m_ready_to_start << std::endl;
            break;
        case aim::sim::simulation::interface::State::SIMULATE:
            if (!m_simulation_running.load())
            {
                m_simulation_running.store(true);
            }
            break;
        case aim::sim::simulation::interface::State::PAUSED:
            break;
        case aim::sim::simulation::interface::State::FINISHED:
            std::cout << to_string(status.m_state) << " end reason: " << status.m_end_reason << std::endl;
            break;
    }
}


void MyCameraClient::ConnectToSimulator()
{
    std::cout << "Connecting to the simulator ..." << std::endl;
    m_simulator = std::make_unique<aim::sim::application::interface::Simulator>(
        aim::sim::network::TcpUdpEndpoint("127.0.0.1:8888"),
        [&](auto ex)
        {
            try
            {
                std::rethrow_exception(ex);
            } catch (const std::exception& e)
            {
                std::cout << "Unhandled error: " << e.what();
                abort();
            }
        });
}

void MyCameraClient::CreateSimulation()
{
    std::cout << "Creating simulation ..." << std::endl;

    auto json_config = R"(
    {
        "world": {
            "update_interval": 40000,
            "map_name": "Highway_Synth_Loop"
        },
        "engine": {
            "raytrace_backend": "dummy",
            "render_backend": "vulkan",
            "render_validation_mode": "off",
            "render_list_dump_filter": "none"
        },
        "performance_data_collecting": false,
        "collect_hardware_info": false
    })"_json;

    m_simulation_config = json_config.get<decltype(m_simulation_config)>();

    bool failed = false;
    std::string end_reason;
    std::atomic_flag flag;
    flag.test_and_set();

    m_simulation = std::make_unique<aim::sim::simulation::interface::SteppedSimulationProxy>(
        *m_simulator, std::chrono::seconds(0), std::chrono::seconds(0), std::nullopt,
        [&](aim::sim::simulation::interface::Status status)
        {
            if (status.m_state == aim::sim::simulation::interface::State::CONFIG)
            {
                flag.clear();
            }
            else if (status.m_state == aim::sim::simulation::interface::State::FINISHED)
            {
                failed = true;
                end_reason = status.m_end_reason;
                flag.clear();
            }
        },
        m_simulation_config);

    while (flag.test_and_set())
        ;
    if (failed)
    {
        std::cout << "End reason: " << end_reason << std::endl;
        throw aim::sim::AimSimException("Initialization error");
    }

    std::cout << "Simulation created with id: " << m_simulation->GetId() << std::endl;
}

void MyCameraClient::CreateScenario()
{
    std::cout << "Creating scenario ..." << std::endl;

    m_aim_scenario_config.scenario_text = file_system::ReadFileAsString("../data/scenarios/Highway_Synth_Loop.json");

    try
    {
        m_aim_scenario = std::make_unique<aim::sim::scenarios::aimscenario::interface::AimScenarioProxy>(
            *m_simulation, [](auto) {}, m_aim_scenario_config);
    } catch (const std::exception& e)
    {
        std::cout << "Error during creating scenario: " << e.what();
        abort();
    }
}

void MyCameraClient::CreateEgo()
{
    std::cout << "Creating ego ..." << std::endl;

    m_ego_config.vehicle_color = "WhiteSolid";
    m_ego_config.vehicle_model = "Toyota Camry 2018";

    try
    {
        m_ego = std::make_unique<aim::sim::ego_vehicle::interface::EgoVehicleProxy>(*m_simulation, "ego", m_ego_config);
    } catch (const std::exception& e)
    {
        std::cout << "Error during configurating ego vehicle: " << e.what();
        abort();
    }
}

/**
 * @brief Fills out minimal camera config
 * 
 * It uses segmentation_enabled parameter to demonstrate the multi message approach
 * 
 * @param m_camera_config type of the camera config (can different for each camera)
 * @param segmentation_enabled flag to capture segmentation image data or not
 */
template <typename CameraConfigType>
void SetCameraConfig(CameraConfigType& m_camera_config, bool segmentation_enabled = false)
{
    m_camera_config.camera_config.emplace();
    m_camera_config.camera_config->position = { 2.49028931f, 0.20981812000000002f, 1.3245098899999999f };
    m_camera_config.camera_config->rotation = { 0.355286f, -0.824738f, 0.157837f };
    m_camera_config.camera_config->width = 500;
    m_camera_config.camera_config->height = 300;
    m_camera_config.camera_config->image_type = aim::sim::resources::camera::interface::ImageType::ColorBayer;
    m_camera_config.camera_config->segmentation_enabled = segmentation_enabled;
    m_camera_config.update_intervals = { aim::sim::time::Duration(40000) };
}


void MyCameraClient::AddSimpleCameraSensorToEgo()
{
    std::cout << "Adding simple camera sensor to Ego ..." << std::endl;

    SetCameraConfig(m_simple_camera_config);

    try
    {
        m_simple_camera = std::make_unique<example::sensors::simple_camera::interface::SimpleCameraSensorProxy>(
            *m_ego, "simple_camera",
            [&](auto msg) {
                std::cout << "Got " << msg.m_name << " sensor message with seq: " << msg.m_sequence_number << " timestamp: " << msg.m_timestamp.count()
                          << std::endl;
            },
            m_simple_camera_config);
    } catch (const std::exception& e)
    {
        std::cout << "Error during simple camera sensor initialization: " << e.what();
        abort();
    }
}

void MyCameraClient::AddMultiMessageCameraSensorToEgo()
{
    std::cout << "Adding multi message camera sensor to Ego ..." << std::endl;

    SetCameraConfig(m_multi_message_camera_config, true);

    try
    {
        m_multi_message_camera = std::make_unique<example::sensors::multi_message_camera::interface::MultiMessageCameraSensorProxy>(
            *m_ego, "multi_message_camera",
            [&](auto msg)
            {
                std::visit(
                    [&](auto&& msg)
                    {
                        SIM_INFO("TEST: Got sensor message: {}, seq: {}, timestamp: {}", msg.m_name, msg.m_sequence_number, msg.m_timestamp);
                        std::cout << "Got " << msg.m_name << " sensor message with type: " << typeid(msg).name() << " seq: " << msg.m_sequence_number
                                  << " timestamp: " << msg.m_timestamp.count() << std::endl;
                    },
                    msg);
            },
            m_multi_message_camera_config);
    } catch (const std::exception& e)
    {
        std::cout << "Error during multi message camera sensor initialization: " << e.what();
        abort();
    }
}

void MyCameraClient::AddZeroCopyCameraSensorToEgo()
{
    std::cout << "Adding zero copy camera sensor to Ego ..." << std::endl;

    SetCameraConfig(m_zero_copy_camera_config);

    try
    {
        m_zero_copy_camera = std::make_unique<example::sensors::zero_copy_camera::interface::ZeroCopyCameraSensorProxy>(
            *m_ego, "zero_copy_camera",
            [&](auto msg)
            {
                std::cout << "Got " << msg.m_name << " sensor message: "
                          << " seq: " << msg.m_sequence_number << " timestamp: " << msg.m_timestamp.count() << std::endl;
            },
            m_zero_copy_camera_config);
    } catch (const std::exception& e)
    {
        std::cout << "Error during zero_copy camera sensor initialization: " << e.what();
        abort();
    }
}

void MyCameraClient::AddAsyncCameraSensorToEgo()
{
    std::cout << "Adding async camera sensor to Ego ..." << std::endl;

    SetCameraConfig(m_async_camera_config);

    try
    {
        m_async_camera = std::make_unique<example::sensors::async_camera::interface::AsyncCameraSensorProxy>(
            *m_ego, "async_camera",
            [&](auto msg) {
                std::cout << "Got " << msg.m_name << " sensor message with seq: " << msg.m_sequence_number << " timestamp: " << msg.m_timestamp.count()
                          << std::endl;
            },
            m_async_camera_config);
    } catch (const std::exception& e)
    {
        std::cout << "Error during async camera sensor initialization: " << e.what();
        abort();
    }
}

int main(int argc, char** argv)
{
    std::cout << "Toolchain version: " << EXAMPLE_TOOLCHAIN_VERSION << std::endl;

    std::vector<std::string> runner_args = aim::sim::StringToCliArgs("--stepped=40000");
    MyCameraClient camera_client(runner_args);

    camera_client.m_cmd_line = std::make_unique<CommandLineParser>("Example: ./my_camera.exe -c zero_copy_camera");
    uint32_t parse_result = camera_client.m_cmd_line->ParseArguments(argc, argv);
    if (parse_result != 0)
    {
        return parse_result;
    }

    camera_client.Configurate();
    return camera_client.Run();
}
