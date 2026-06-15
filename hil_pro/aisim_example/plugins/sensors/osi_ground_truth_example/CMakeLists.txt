add_toolchain_plugin(
    osi_ground_truth_example
    INTERFACE_HEADERS
        interface/example/sensors/osi_ground_truth_example/interface/osi_ground_truth_sensor_proxy.h
        interface/example/sensors/osi_ground_truth_example/interface/osi_ground_truth_sensor_messages.h
    LIB_HEADERS
        include/example/sensors/osi_ground_truth_example/osi_ground_truth_sensor.h
    SOURCES
        src/osi_ground_truth_sensor.cpp
        src/osi_ground_truth_sensor_factory.cpp
    )

