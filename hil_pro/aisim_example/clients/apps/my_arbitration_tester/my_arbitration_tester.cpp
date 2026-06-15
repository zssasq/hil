/*
Copyright 2025, AIMOTIVE

This software is aiMotive Kft ("AIMOTIVE") copyrighted materials, and your use is governed by the
express license under which they were provided to you ("License"), either under End User License Agreement,
or Software License Agreement for the use of aiSim as the case may be.
*/

#include "my_arbitration_tester.h"

#include <aimotive/simulator/simulation/interface/real_time_simulation_proxy.h>
#include <aimotive/simulator/simulation/interface/stepped_simulation_proxy.h>

#include <iostream>


MyArbitrationTester::MyArbitrationTester(int argc, char** argv)
    : m_args(argv + 1, argv + argc)
{
}

int MyArbitrationTester::Run()
{
    try
    {
        m_cmd_line.ParseCLI(m_args);

        ConnectToSimulator();
        ConnectToSimulation();
        AddEgoAndDrivingPlugins();
        int counter = 0;
        bool terminate = false;
        {
            std::unique_lock<std::mutex> guard(m_simulation_running_mutex);
            m_simulation_running_condition.wait(guard, [this] { return m_simulation_running || m_terminate; });
            terminate = m_terminate;
        }
        if (!terminate)
        {
            aim::sim::sensors::common::interface::DetailedVehicleEngageMode engage_mode;

            engage_mode.m_longitudinal.m_enabled = true;
            engage_mode.m_longitudinal.m_modifiers.m_use_emergency_brake = true;
            m_high_level_driving->Activate(true);
            m_high_level_driving->EngageMode(engage_mode);

            while (counter < 12 && m_high_level_driving)
            {
                ++counter;
                std::this_thread::sleep_for(std::chrono::milliseconds(500));
                std::cout << "Try emergency brake with acceleration:" << counter * (-8.f) << std::endl;
                m_high_level_driving->EmergencyBrakeMpss(counter * (-8.f));
            }
            if (m_simulation)
            {
                m_simulation->AbortScenarios();
            }
        }
        return 0;

    } catch (const args::Completion& e)
    {
        std::cout << e.what() << std::endl;
        return 0;
    } catch (const args::Help&)
    {
        std::cout << m_cmd_line << std::endl;
        return 0;
    } catch (const args::ParseError& e)
    {
        std::cerr << e.what() << std::endl;
        std::cerr << m_cmd_line;
        return 1;
    } catch (const args::ValidationError& e)
    {
        std::cerr << e.what() << std::endl;
        return 1;
    } catch (const args::Error& e)
    {
        std::cerr << e.what() << std::endl;
        return 1;
    } catch (const std::exception& e)
    {
        std::cerr << e.what() << std::endl;
        return 2;
    }
}

void MyArbitrationTester::OnSimulationStatus(aim::sim::simulation::interface::Status& status)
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
            if (!m_simulation_running)
            {
                std::unique_lock<std::mutex> guard(m_simulation_running_mutex);
                m_simulation_running = true;
                guard.unlock();
                m_simulation_running_condition.notify_all();
            }
            break;
        case aim::sim::simulation::interface::State::PAUSED:
            break;
        case aim::sim::simulation::interface::State::FINISHED:
            std::cout << to_string(status.m_state) << " end reason: " << status.m_end_reason << std::endl;
            std::unique_lock<std::mutex> guard(m_simulation_running_mutex);
            m_terminate = true;
            guard.unlock();
            m_simulation_running_condition.notify_all();
            break;
    }
}


void MyArbitrationTester::ConnectToSimulator()
{
    std::cout << "Creating simulator object" << std::endl;
    m_simulator = std::make_unique<aim::sim::application::interface::Simulator>(
        aim::sim::network::TcpUdpEndpoint(m_cmd_line.m_address.Get()),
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

void MyArbitrationTester::ConnectToSimulation()
{
    uint32_t simulation_id;
    if (m_cmd_line.m_simulation_id)
    {
        simulation_id = m_cmd_line.m_simulation_id.Get();
    }
    else if (auto simulation_info_opt = m_simulator->GetSimulationInfo(); simulation_info_opt)
    {
        simulation_id = simulation_info_opt->m_simulation_id;
    }
    else
    {
        throw std::runtime_error(
            "The simulator server has no configured simulation to run. (The \"configurator\" client can be used to create a configured simulation first.)");
    }

    std::cout << "Getting simulation: " << simulation_id << std::endl;
    if (m_cmd_line.m_stepped)
    {
        m_simulation = std::make_unique<aim::sim::simulation::interface::SteppedSimulationProxy>(
            *m_simulator, simulation_id, [&](auto status) { OnSimulationStatus(status); });
    }
    else
    {
        m_simulation = std::make_unique<aim::sim::simulation::interface::RealTimeSimulationProxy>(
            *m_simulator, simulation_id, [&](auto status) { OnSimulationStatus(status); });
    }
}

void MyArbitrationTester::AddEgoAndDrivingPlugins()
{
    auto ego_names = m_simulation->GetEgoVehicles();
    if (!ego_names.empty())
    {
        m_ego = std::make_unique<aim::sim::ego_vehicle::interface::EgoVehicleProxy>(*m_simulation, *ego_names.begin());
        m_arbitration = std::make_unique<example::arbitration::minimal_arbitration::interface::MinimalArbitrationProxy>(*m_ego, "minimal_arbitration");
        m_high_level_driving = std::make_unique<aim::sim::high_level_driving::interface::HighLevelDrivingProxy>(*m_ego, "driving");


        m_aim_scenario = std::make_unique<aim::sim::scenarios::aimscenario::interface::AimScenarioProxy>(
            *m_simulation,
            [](auto msg)
            {
                for (const auto& signal : msg.m_signals)
                {
                    std::cout << "Signal arrived: " << signal << std::endl;
                }
            });
    }
}


int main(int argc, char** argv)
{
    std::cout << "Toolchain version: " << EXAMPLE_TOOLCHAIN_VERSION << std::endl;

    MyArbitrationTester arbitration_tester{ argc, argv };
    return arbitration_tester.Run();
}
