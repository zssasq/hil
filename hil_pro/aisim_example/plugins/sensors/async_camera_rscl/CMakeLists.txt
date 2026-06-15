
find_package(TBB REQUIRED)
find_package(Protobuf MODULE REQUIRED)

# find_package_sense(ADFramework REQUIRED COMPONENTS ad_utils ad_log ad_time ad_rscl)
message(STATUS "Found Protobuf version ${Protobuf_VERSION} at ${PROTOBUF_ROOT}, ${PROTOBUF_LIBRARY}")

add_toolchain_plugin(
    rscl_async_camera
    INTERFACE_HEADERS
        interface/example/sensors/async_camera_rscl/interface/async_camera_sensor_proxy.h
        interface/example/sensors/async_camera_rscl/interface/async_camera_sensor_messages.h
    INTERFACE_LINK_LIBRARIES
         aisim::sensors_common_interface
         aisim::traffic_light_utils_interface
    LIB_HEADERS
        include/example/sensors/async_camera_rscl/async_camera_sensor.h
        include/example/sensors/async_camera_rscl/rscl_sender.h
    SOURCES
        src/async_camera_sensor.cpp
        src/async_camera_sensor_factory.cpp
        src/rscl_sender.cpp
    LINK_LIBRARIES
        ${PROTOBUF_LIBRARY}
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
        hil_common
)


# get_target_property(libs rscl_async_camera LINK_LIBRARIES)
# message(STATUS "rscl_async_camera linked with: ${libs}")


# target_link_directories(rscl_async_camera
#     PRIVATE
#         ${SENSEAUTO_3RD_LIBRARY_DIRS}
# )