find_package(fakeit CONFIG REQUIRED)

add_toolchain_plugin(
    minimal_radar_sensor
    INTERFACE_HEADERS
        interface/example/sensors/minimal_radar/interface/minimal_radar_messages.h
        interface/example/sensors/minimal_radar/interface/minimal_radar_sensor_proxy.h
    LIB_HEADERS
        include/example/sensors/minimal_radar/minimal_radar_sensor.h
    SOURCES
        src/minimal_radar_sensor.cpp
        src/minimal_radar_sensor_factory.cpp
    LINK_LIBRARIES
        PUBLIC
            aisim::sdk

            toolchain_example::example_radar_raytracer
    )

set(COMMON_TEST_SOURCES
    test/minimal_radar_sensor_test.cpp
    test/minimal_radar_sensor_test.h)

add_extra_plugin_test(
    minimal_radar_sensor_capture_test
    PLUGIN
        minimal_radar_sensor
    SOURCES
        ${COMMON_TEST_SOURCES}
        test/minimal_radar_sensor_capture_test.cpp
    LINK_LIBRARIES
        fakeit::fakeit
)

add_extra_plugin_test(
    minimal_radar_sensor_setup_from_config_test
    PLUGIN
        minimal_radar_sensor
    SOURCES
        ${COMMON_TEST_SOURCES}
        test/minimal_radar_sensor_setup_from_config_test.cpp
    LINK_LIBRARIES
        fakeit::fakeit
)