add_toolchain_client(
        my_exporter
    SOURCES
        my_exporter.cpp

        export_tasks/JSONCollectorTask.h
        export_tasks/PNGCameraExportTask.h
    LINK_LIBRARIES
        tc_core::config
        tc_core::configurator_application
        tc_core::exporter_application
        tc_core::file_system
        tc_core::sensor_exporter
        toolchain_example::client_sdk
        toolchain_example::minimal_radar_sensor_interface
        toolchain_example::example_sensors_simple_camera_interface
)
