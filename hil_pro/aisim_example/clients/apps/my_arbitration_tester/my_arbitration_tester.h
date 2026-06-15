/*
Copyright 2025, AIMOTIVE

This software is aiMotive Kft ("AIMOTIVE") copyrighted materials, and your use is governed by the
express license under which they were provided to you ("License"), either under End User License Agreement,
or Software License Agreement for the use of aiSim as the case may be.
*/

#include <args.hxx>

#include <aimotive/simulator/application/interface/simulator.h>
#include <aimotive/simulator/ego_vehicle/interface/ego_vehicle_proxy.h>
#include <aimotive/simulator/high_level_driving/interface/high_level_driving_proxy.h>
#include <aimotive/simulator/scenarios/aimscenario/interface/aimscenario_proxy.h>

#include <example/arbitration/minimal_arbitration/interface/minimal_arbitration_proxy.h>

/// @brief Command-line argument parser class
class CommandLine : public args::ArgumentParser
{
public:
    /// @brief Constructor for the command-line argument parser
    CommandLine()
        : ArgumentParser("Arbitration tester")
    {
    }
    args::HelpFlag m_help = args::HelpFlag(*this, "help", "Display this help menu", { 'h', "help" });  ///< Help flag
    args::ValueFlag<std::string> m_address =
        args::ValueFlag<std::string>(*this, "address", "Server address", { 'a', "address" }, "127.0.0.1:8888");                  ///< Server address
    args::ValueFlag<uint32_t> m_simulation_id = args::ValueFlag<uint32_t>(*this, "id", "Simulation id", { 's', "simulation" });  ///< Simulation id
    args::Flag m_stepped = args::Flag(*this, "stepped", "Stepped simulation(realtime, if not set)", { "stepped" }, false);       ///< Stepped simulation flag
};

///
/// @brief
///     Arbitration tester client
///
/// @details
///     Using the example toolchain's MinimaArbitration plugin, the client tries to engage and activate AEB.
///     The MinimalArbitration will only let this happen if the emergency brake throttle is below 35 m/s^2.
///     This client will increase the deceleration through high_level_driving plugin
///     to prove that the server will use the set arbitration plugin.
///     After reaching the limit, the ego should stop.
///
///
class MyArbitrationTester
{
public:
    /// @brief Construct from command-line arguments
    MyArbitrationTester(int argc, char** argv);

    /// @brief Runs the application, connects to the server, and starts the simulation
    int Run();

protected:
    /// @brief Connects to the simulator
    void ConnectToSimulator();

    /// @brief Connects to the simulation
    void ConnectToSimulation();

    /// @brief Adds the ego vehicle and driving plugins
    void AddEgoAndDrivingPlugins();

    /// @brief Simulation status callback
    /// @param status Simulation status
    void OnSimulationStatus(aim::sim::simulation::interface::Status& status);

    std::vector<std::string> m_args;  ///< Command-line arguments
    CommandLine m_cmd_line;           ///< Command-line argument parser

    std::unique_ptr<aim::sim::application::interface::Simulator> m_simulator;                                      ///< Simulator
    std::unique_ptr<aim::sim::simulation::interface::SimulationProxyBase> m_simulation;                            ///< Simulation proxy
    std::unique_ptr<aim::sim::ego_vehicle::interface::EgoVehicleProxy> m_ego;                                      ///< Ego vehicle proxy
    std::unique_ptr<example::arbitration::minimal_arbitration::interface::MinimalArbitrationProxy> m_arbitration;  ///< Arbitration plugin proxy
    std::unique_ptr<aim::sim::high_level_driving::interface::HighLevelDrivingProxy> m_high_level_driving;          ///< High-level driving plugin proxy
    std::unique_ptr<aim::sim::scenarios::aimscenario::interface::AimScenarioProxy> m_aim_scenario;                 ///<  AimScenario proxy

    std::mutex m_simulation_running_mutex;                   ///< Simulation running mutex
    std::condition_variable m_simulation_running_condition;  ///< Simulation running condition
    bool m_simulation_running = false;                       ///< Simulation running flag
    bool m_terminate = false;                                ///< Terminate flag
};
