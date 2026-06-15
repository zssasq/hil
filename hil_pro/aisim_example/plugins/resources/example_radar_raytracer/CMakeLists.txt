add_toolchain_plugin(
    example_radar_raytracer
    INTERFACE_HEADERS
        interface/example/resources/example_radar_raytracer/interface/example_radar_raytracer_config.h
    LIB_HEADERS
        include/example/resources/example_radar_raytracer/example_radar_raytracer.h
    SOURCES
        src/example_radar_raytracer.cpp
    LINK_LIBRARIES
    PUBLIC
        aisim::segmentation_settings
    )
target_include_directories(example_radar_raytracer PRIVATE shaders)

install(
    DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/shaders
    DESTINATION ${AIMSIM_TOOLCHAIN_PLUGIN_INSTALL_PATH}/lib
    COMPONENT ${AIMSIM_TOOLCHAIN_PLUGIN_SERVER_COMPONENT}
)
