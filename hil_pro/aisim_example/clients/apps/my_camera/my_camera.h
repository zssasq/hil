/*
Copyright 2025, AIMOTIVE

This software is aiMotive Kft ("AIMOTIVE") copyrighted materials, and your use is governed by the
express license under which they were provided to you ("License"), either under End User License Agreement,
or Software License Agreement for the use of aiSim as the case may be.
*/

#include <args.hxx>
#include <runner_application.h>


#include <aimotive/simulator/application/interface/simulator.h>
#include <aimotive/simulator/utils/simutils/interface/cli_args.h>
#include <aimotive/simulator/ego_vehicle/interface/ego_vehicle_proxy.h>
#include <aimotive/simulator/high_level_driving/interface/high_level_driving_proxy.h>
#include <aimotive/simulator/scenarios/aimscenario/interface/aimscenario_proxy.h>
#include <aimotive/simulator/simulation/interface/simulation_messages_json_serializer.h>

#include <example/sensors/simple_camera/interface/simple_camera_sensor_messages.h>
#include <example/sensors/simple_camera/interface/simple_camera_sensor_proxy.h>

#include <example/sensors/multi_message_camera/interface/multi_message_camera_sensor_messages.h>
#include <example/sensors/multi_message_camera/interface/multi_message_camera_sensor_proxy.h>

#include <example/sensors/zero_copy_camera/interface/zero_copy_camera_sensor_messages.h>
#include <example/sensors/zero_copy_camera/interface/zero_copy_camera_sensor_proxy.h>

#include <example/sensors/async_camera/interface/async_camera_sensor_messages.h>
#include <example/sensors/async_camera/interface/async_camera_sensor_proxy.h>

class CommandLineParser : public args::ArgumentParser
{
public:
    CommandLineParser(const std::string& description)
        : ArgumentParser(description)
    {
    }


    uint32_t ParseArguments(int argc, char** argv)
    {
        try
        {
            ParseCLI(argc, argv);
            return 0;
        } catch (const args::Completion& e)
        {
            std::cout << e.what();
            return 1;
        } catch (const args::Help&)
        {
            PrintHelp();
            return 2;
        } catch (const args::ParseError& e)
        {
            std::cerr << e.what() << std::endl;
            std::cerr << *this;
            return 3;
        } catch (const std::exception& e)
        {
            std::cerr << e.what() << std::endl;
            return 4;
        }
    }
    static void PrintHelp()
    {
        std::cout << "----------------------------------------------------------------------------------" << std::endl;
        std::cout << "The available flags for" << std::endl;
        std::cout << "\"--camera_type (-c)\":" << std::endl;
        std::cout << "\t simple_camera" << std::endl;
        std::cout << "\t multi_message_camera" << std::endl;
        std::cout << "\t zero_copy_camera" << std::endl;
        std::cout << "\t async_camera" << std::endl;
        std::cout << "----------------------------------------------------------------------------------" << std::endl;
        std::cout << "For example: ./my_camera.exe -c zero_copy_camera" << std::endl;
    }

    args::HelpFlag m_help = args::HelpFlag(*this, "help", "Display this help menu", { 'h', "help" });
    args::ValueFlag<std::string> m_camera_type = args::ValueFlag<std::string>(*this, "camera_type", "Camera type", { 'c', "camera_type" }, "simple_camera");
};

/**
 * @brief Example client to demon camera sensor messaging
 *
 * 1. Configures a simulation: connects to the simulator, creates a simulation, a scenario and an ego vehicle with minimal configurations.
 * 2. Adds the chosen camera sensor to the ego.
 * 3. Runs the simulation.
 * 
 * It demonstrates how the camera sensor messages arrive via the printouts in the sensors's callback functions.
 */
class MyCameraClient : public ::aim::sim::runner_application::RunnerApplication
{
public:
    using RunnerApplication::RunnerApplication;

    void Configurate();
    std::unique_ptr<CommandLineParser> m_cmd_line;

private:
    void ConnectToSimulator();
    void CreateSimulation();
    void CreateScenario();
    void CreateEgo();

    void AddCameraSensorToEgo();
    void AddSimpleCameraSensorToEgo();
    void AddMultiMessageCameraSensorToEgo();
    void AddZeroCopyCameraSensorToEgo();
    void AddAsyncCameraSensorToEgo();

    void OnSimulationStatus(aim::sim::simulation::interface::Status& status);

    std::unique_ptr<aim::sim::application::interface::Simulator> m_simulator;
    std::unique_ptr<aim::sim::simulation::interface::SimulationProxyBase> m_simulation;
    std::unique_ptr<aim::sim::scenarios::aimscenario::interface::AimScenarioProxy> m_aim_scenario;
    std::unique_ptr<aim::sim::ego_vehicle::interface::EgoVehicleProxy> m_ego;
    std::unique_ptr<example::sensors::simple_camera::interface::SimpleCameraSensorProxy> m_simple_camera;
    std::unique_ptr<example::sensors::multi_message_camera::interface::MultiMessageCameraSensorProxy> m_multi_message_camera;
    std::unique_ptr<example::sensors::zero_copy_camera::interface::ZeroCopyCameraSensorProxy> m_zero_copy_camera;
    std::unique_ptr<example::sensors::async_camera::interface::AsyncCameraSensorProxy> m_async_camera;

    aim::sim::simulation::interface::Config m_simulation_config;
    aim::sim::scenarios::aimscenario::interface::Config m_aim_scenario_config;
    aim::sim::ego_vehicle::interface::Config m_ego_config;
    example::sensors::simple_camera::interface::Config m_simple_camera_config;
    example::sensors::multi_message_camera::interface::Config m_multi_message_camera_config;
    example::sensors::zero_copy_camera::interface::Config m_zero_copy_camera_config;
    example::sensors::async_camera::interface::Config m_async_camera_config;

    std::atomic<bool> m_simulation_running{ false };
};
