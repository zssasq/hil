/*
Copyright 2025, AIMOTIVE

This software is aiMotive Kft ("AIMOTIVE") copyrighted materials, and your use is governed by the
express license under which they were provided to you ("License"), either under End User License Agreement,
or Software License Agreement for the use of aiSim as the case may be.
*/

#include <runner_application.h>

#include <iostream>

/// @brief Example of a custom runner implementation which connects to the simulator and runs the configured simulation
class MyRunnerApplication : public ::aim::sim::runner_application::RunnerApplication
{
public:
    using RunnerApplication::RunnerApplication;

private:
    /// @brief Executed before the simulation starts
    void PreStart() override
    {
        std::cout << "My runner: PreStart called" << std::endl;
    }

    /// @brief Executed after the simulation starts
    void PostStart() override
    {
        std::cout << "My runner: PostStart called" << std::endl;
    }

    /// @brief Executed before the simulation steps
    void PreStep() override
    {
        std::cout << "My runner: PreStep called" << std::endl;
    }

    /// @brief Executed after the simulation steps
    void PostStep() override
    {
        std::cout << "My runner: PostStep called" << std::endl;
    }
};

int main(int argc, char** argv)
{
    std::cout << "Toolchain version: " << EXAMPLE_TOOLCHAIN_VERSION << std::endl;

    MyRunnerApplication runner{ argc, argv };
    return runner.Run();
}
