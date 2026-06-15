find_package(fakeit CONFIG REQUIRED)

add_toolchain_plugin(
    example_visualizer_sensor
    INTERFACE_HEADERS
        interface/example/sensors/visualizer/interface/example_visualizer_sensor_messages.h
        interface/example/sensors/visualizer/interface/example_visualizer_sensor_proxy.h
    LIB_HEADERS
        include/example/sensors/visualizer/include/example_visualizer_sensor.h
    SOURCES
        src/example_visualizer_sensor.cpp
    LINK_LIBRARIES
    TEST_LINK_LIBRARIES
        fakeit::fakeit
    )
