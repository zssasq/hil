/*
Copyright 2025, AIMOTIVE

This software is aiMotive Kft ("AIMOTIVE") copyrighted materials, and your use is governed by the
express license under which they were provided to you ("License"), either under End User License Agreement,
or Software License Agreement for the use of aiSim as the case may be.
*/

#include <configurator_application.h>
#include <exporter_configurator_command_line_parser.h>

#include "export_tasks/JSONCollectorTask.h"
#include "export_tasks/PNGCameraExportTask.h"

#include <example/sensors/minimal_radar/interface/minimal_radar_sensor_proxy.h>
#include <example/sensors/simple_camera/interface/simple_camera_sensor_proxy.h>

#include "file_utils.h"

#include <iostream>
#include <fmt/chrono.h>

std::filesystem::path
GetOutputPath(const std::string& sensor_name, const std::string& pattern, const std::chrono::time_point<std::chrono::system_clock>& start_time)
{
    return std::filesystem::path(fmt::format(
        pattern, fmt::arg("START_DATETIME", fmt::localtime(std::chrono::system_clock::to_time_t(start_time))), fmt::arg("SENSOR_NAME", sensor_name)));
}

int main(int argc, char** argv)
{
    std::shared_ptr<ExporterConfiguratorCommandLineParser> argparser = std::make_shared<ExporterConfiguratorCommandLineParser>();
    if (!argparser->ParseArgsAndHandleExceptions(argc, argv))
    {
        return 1;
    }

    std::vector<std::string> configurator_args = aim::sim::StringToCliArgs(argparser->m_configurator_args.Get());
    aim::sim::configurator_application::ConfiguratorApplication configurator_application(configurator_args);
    // Configurate custom sensor
    configurator_application.SetConfiguratorCreatorForAimLikeSensorWithSchema<example::sensors::simple_camera::interface::SimpleCameraSensorProxy>(
        "camera_sensor");

    std::vector<std::string> exporter_args = aim::sim::StringToCliArgs(argparser->m_exporter_args.Get());
    aim::sim::exporter_application::ExporterApplication exporter_application(exporter_args);


    exporter_application.SetSensorExporterCreatorForAimLikeSensorType<
        example::sensors::simple_camera::interface::SimpleCameraSensorProxy, example::sensors::simple_camera::interface::ColorImageMessage>(
        "example_sensors_simple_camera");

    // ExportTasks derived from ExportTaskBase can be registered with the macro below
    EXPORTER_REGISTER_TASK(exporter_application, PNGCameraExportTask)

    // ExportTask derived from IExportTask can have custom constructors and need custom task creator functions that are registered with RegisterTask
    JsonCollectorTask<example::sensors::minimal_radar::interface::RadarMessage>::JsonBuffer json_buffer;
    std::filesystem::path json_output_folder;
    auto json_collector_task_creator = [&json_buffer, &json_output_folder](auto, auto sensor_name, auto config, auto start_time)
    {
        json_output_folder = GetOutputPath(sensor_name, config.output_path_pattern, start_time);
        return std::make_shared<JsonCollectorTask<aim::sim::sensors::radar::interface::RadarMessage>>(json_buffer);
    };
    exporter_application.RegisterTask("json_collector", json_collector_task_creator);

    configurator_application.Run();
    std::this_thread::sleep_for(std::chrono::seconds(argparser->m_exporter_start_timeout.Get()));
    int run_result = exporter_application.Run();

    // After the exporter finished save the json_buffer filled by JsonCollectorTask
    std::filesystem::create_directories(json_output_folder);
    file_system::WriteStringToPath(json_output_folder / "radar_data.json", nlohmann::json(json_buffer).dump(4));
    return run_result;
}
