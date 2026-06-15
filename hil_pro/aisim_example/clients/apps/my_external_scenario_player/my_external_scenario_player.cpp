/*
Copyright 2025, AIMOTIVE

This software is aiMotive Kft ("AIMOTIVE") copyrighted materials, and your use is governed by the
express license under which they were provided to you ("License"), either under End User License Agreement,
or Software License Agreement for the use of aiSim as the case may be.
*/

#include <external_scenario_application.h>

#include "callbacks/add_actor.h"
#include "callbacks/es_actor_placement.h"
#include "callbacks/light_control_test.h"
#include "callbacks/replay_scenario.h"
#include "callbacks/es_pedestrian.h"

/// @brief Command line parser for the external scenario player
class CommandLineParser : public CommandLine
{
public:
    /// @brief Constructor for the command line parser
    /// @param description Description of the command line parser
    /// @param epilog Epilog of the command line parser
    CommandLineParser(const std::string& description, const std::string& epilog = std::string())
        : CommandLine(description, epilog)
    {
    }

    /// @brief Parse the command line arguments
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
            std::cout << *this;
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


    args::ValueFlag<std::string> callback_type = args::ValueFlag<std::string>(
        *this,
        "callback_type",
        "Callback type for replay",
        { "callback_type" },
        "replay_scenario",
        args::Options::Required);  ///< Callback type
};

using namespace aim::sim::external_scenario_application;

/// @brief Factory function for creating callback containers
/// @param name Name of the callback container
/// @return The selected callback container
std::unique_ptr<CallbackContainerBase> MakeCallbackContainer(std::string_view name)
{
    if (name == "add_actor")
    {
        return std::make_unique<AddActorCallbackContainer>();
    }
    else if (name == "light_control_test")
    {
        return std::make_unique<LightControlTestCallbackContainer>();
    }
    else if (name == "replay_scenario")
    {
        return std::make_unique<ReplayScenarioCallbackContainer>();
    }
    else if (name == "es_pedestrian")
    {
        return std::make_unique<ExternalScenarioPedestrianCallbackContainer>();
    }
    else if (name == "es_actor_placement")
    {
        return std::make_unique<ExternalScenarioActorPlacementContainer>();
    }
    else
    {
        return std::make_unique<CallbackContainerBase>();
    }
}

int main(int argc, char** argv)
{
    std::unique_ptr<CommandLineParser> cmd_line = std::make_unique<CommandLineParser>(
        "For example:"
        "\n./my_external_scenario_player --output=C:/aimsim/output/out.txt --address=127.0.0.1:8888 --simulation=0 --callback_type=add_actor"
        "\n./my_external_scenario_player --callback_type=add_actor");
    uint32_t parse_result = cmd_line->ParseArguments(argc, argv);
    if (parse_result != 0)
    {
        return parse_result;
    }

    auto callback_container = MakeCallbackContainer(cmd_line->callback_type.Get());
    ExternalScenarioApplication app(std::move(cmd_line));

    app.RegisterCallbacks(*callback_container);

    app.Run();

    return 0;
}
