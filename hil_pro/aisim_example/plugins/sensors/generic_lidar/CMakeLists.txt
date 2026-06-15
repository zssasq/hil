add_toolchain_plugin(
    generic_sensors_lidar
    INTERFACE_HEADERS
        interface/generic/sensors/lidar/interface/atx100_udp_messages.h
        interface/generic/sensors/lidar/interface/generic_lidar_debug_sensor_proxy.h
        interface/generic/sensors/lidar/interface/generic_lidar_sensor_messages.h
        interface/generic/sensors/lidar/interface/generic_lidar_sensor_proxy.h
    INTERFACE_LINK_LIBRARIES
        tc_core::lidar_sensor_interface
    LIB_HEADERS
        include/generic/sensors/lidar/generic_lidar_sensor.h
    SOURCES
        src/generic_lidar_sensor.cpp
        src/generic_lidar_factory.cpp
    LINK_LIBRARIES
        PUBLIC
            aisim::network
            aisim::logger
            aisim::scheduler
            aisim::sensors_common
            aisim::sensors_common_internal_interface
            tc_core::lidar_sensor_interface
            aisim::simulation_internal_interface
            aisim::ego_vehicle_internal_interface
            aisim::utils_formatters_internal_interface
            aisim::segmentation_settings
            aisim::resources_lidar_raytracer
            aisim::sensor_api
)

# 交付版：不暴露诊断/调试开关，避免交付面复杂化（仍保留核心协议与时序逻辑）
target_compile_definitions(generic_sensors_lidar PRIVATE
    GENERIC_LIDAR_ENABLE_DEBUG_FEATURES=0
)

# Debug版：开启诊断/环境变量开关；协议与 schema 与交付版保持一致（仅 factory/plugin_id 不同）
add_toolchain_plugin(
    generic_sensors_lidar_debug
    INTERFACE_HEADERS
        interface/generic/sensors/lidar/interface/atx100_udp_messages.h
        interface/generic/sensors/lidar/interface/generic_lidar_debug_sensor_proxy.h
        interface/generic/sensors/lidar/interface/generic_lidar_sensor_messages.h
        interface/generic/sensors/lidar/interface/generic_lidar_sensor_proxy.h
    INTERFACE_LINK_LIBRARIES
        tc_core::lidar_sensor_interface
    LIB_HEADERS
        include/generic/sensors/lidar/generic_lidar_sensor.h
    SOURCES
        src/generic_lidar_sensor.cpp
        src/generic_lidar_debug_factory.cpp
    LINK_LIBRARIES
        PUBLIC
            aisim::network
            aisim::logger
            aisim::scheduler
            aisim::sensors_common
            aisim::sensors_common_internal_interface
            tc_core::lidar_sensor_interface
            aisim::simulation_internal_interface
            aisim::ego_vehicle_internal_interface
            aisim::utils_formatters_internal_interface
            aisim::segmentation_settings
            aisim::resources_lidar_raytracer
            aisim::sensor_api
)

target_compile_definitions(generic_sensors_lidar_debug PRIVATE
    GENERIC_LIDAR_ENABLE_DEBUG_FEATURES=1
)

# TCP 控制平面（端口固定 51007）：交付版编译进来，运行时默认启用（bind IP 由 config/env/默认值决定）。
if(LINUX)
    find_package(Threads REQUIRED)

    foreach(_tgt IN ITEMS generic_sensors_lidar generic_sensors_lidar_debug)
        target_sources(${_tgt} PRIVATE
            tcp_control/tcp.c
        )

        target_include_directories(${_tgt} PRIVATE
            "${CMAKE_CURRENT_SOURCE_DIR}/tcp_control"
            "${CMAKE_CURRENT_SOURCE_DIR}/tcp_control/compat/include"
        )

        target_link_libraries(${_tgt} PRIVATE
            Threads::Threads
        )

        target_compile_definitions(${_tgt} PRIVATE
            GENERIC_LIDAR_TCP_CONTROL=1
        )
    endforeach()
elseif(WIN32)
    # Windows 交付：始终带 TCP 能力（端口固定 51007），实现使用 header-only ASIO + WinSock。
    find_package(asio CONFIG REQUIRED)

    foreach(_tgt IN ITEMS generic_sensors_lidar generic_sensors_lidar_debug)
        target_sources(${_tgt} PRIVATE
            tcp_control/tcp_control_plane_asio.cpp
        )

        target_include_directories(${_tgt} PRIVATE
            "${CMAKE_CURRENT_SOURCE_DIR}/tcp_control"
        )

        target_link_libraries(${_tgt} PRIVATE
            asio::asio
            ws2_32
        )

        target_compile_definitions(${_tgt} PRIVATE
            GENERIC_LIDAR_TCP_CONTROL=1
        )
    endforeach()
else()
    foreach(_tgt IN ITEMS generic_sensors_lidar generic_sensors_lidar_debug)
        target_compile_definitions(${_tgt} PRIVATE
            GENERIC_LIDAR_TCP_CONTROL=0
        )
    endforeach()
endif()
