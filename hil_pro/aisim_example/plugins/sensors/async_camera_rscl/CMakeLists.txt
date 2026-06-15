find_package(TBB REQUIRED)
find_package(ADRscl REQUIRED)

add_toolchain_plugin(
    example_sensors_async_camera
    INTERFACE_HEADERS
        interface/example/sensors/async_camera/interface/async_camera_sensor_proxy.h
        interface/example/sensors/async_camera/interface/async_camera_sensor_messages.h
    INTERFACE_LINK_LIBRARIES
         aisim::sensors_common_interface
         aisim::traffic_light_utils_interface
    LIB_HEADERS
        include/example/sensors/async_camera/async_camera_sensor.h
    SOURCES
        src/async_camera_sensor.cpp
        src/async_camera_sensor_factory.cpp
    LINK_LIBRARIES
        ## 注意:hil_common 必须在 aisim sdk之前
        hil_common
        aisim::network
        aisim::logger
        aisim::scheduler
        aisim::sensors_common
        aisim::sensors_common_internal_interface
        aisim::resources_camera_interface
        aisim::utils_formatters_internal_interface
        aisim::segmentation_settings
        aisim::traffic_light_utils_internal_interface
        TBB::tbb
)


# target_link_directories(example_sensors_async_camera
#     PRIVATE
#         ${SENSEAUTO_3RD_LIBRARY_DIRS}
# )