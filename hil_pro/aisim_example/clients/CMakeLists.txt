# adding server side thirdparties
if(WIN32)
    list(APPEND CMAKE_PREFIX_PATH ${aisim_sdk_SOURCE_DIR}/aisim-${AISIM_VERSION}/sdk/thirdparties)
    list(APPEND CMAKE_PREFIX_PATH ${aisim_sdk_SOURCE_DIR}/aisim-${AISIM_VERSION}/sdk/cmake_thirdparty)
    set(AIMSIM_TEST_RUNTIME_BINARIES "${aisim_sdk_SOURCE_DIR}/aisim-${AISIM_VERSION}/sdk/thirdparties//windows_runtime/bin")
else()
    list(APPEND CMAKE_PREFIX_PATH ${aisim_sdk_SOURCE_DIR}/opt/aiMotive/aisim-${AISIM_VERSION}/sdk/thirdparties)
    list(APPEND CMAKE_PREFIX_PATH ${aisim_sdk_SOURCE_DIR}/opt/aiMotive/aisim-${AISIM_VERSION}/sdk/cmake_thirdparty)
endif()

find_package(aisim ${AISIM_VERSION} COMPONENTS client_sdk)

find_package(tc_core ${AISIM_VERSION} COMPONENTS client_sdk)

tc_core_enable_client_libs(
    config
    configurator_application
    exporter_application
    external_scenario_application
    file_system
    monitor_application
    runner_application
    sensor_exporter
    step_barrier
    viewport_camera_wrapper
)

add_subdirectory(apps)
# add_subdirectory(libs)


add_toolchain_client_dir(python_clients)
add_toolchain_client_data_dir(data)

aimsim_copy_folder(${CMAKE_CURRENT_SOURCE_DIR}/tools ${AIMSIM_TOOLCHAIN_PLUGIN_RELATIVE_ROOT})
install(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/tools
    DESTINATION ${AIMSIM_TOOLCHAIN_PLUGIN_INSTALL_PATH}
    COMPONENT ${AIMSIM_TOOLCHAIN_CLIENT_COMPONENT}
)

# env config
set(HIL_BENCH $ENV{HIL_BENCH})

