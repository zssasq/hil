# add_subdirectory(my_arbitration_tester)
add_subdirectory(my_configurator)
# add_subdirectory(my_camera)
# add_subdirectory(my_driver)
# add_subdirectory(my_exporter)
# add_subdirectory(my_external_scenario_player)
# add_subdirectory(my_monitor)
# add_subdirectory(my_runner)
# add_subdirectory(my_subscriber)
add_subdirectory(hil_client_thor)
# add_subdirectory(my_subscriber_bak)
add_subdirectory(my_subscriber_lidar)


if (ENABLE_TOOLS)
    add_subdirectory(camera_view_zmq)
endif(ENABLE_TOOLS)

copy_clients_dependencies(
    COPY_TARGET_NAME
        example_toolchain_copy
    TARGETS
        # my_arbitration_tester
        my_configurator
        # my_camera
        # my_driver
        # my_exporter
        # my_external_scenario_player
        # my_monitor
        # my_runner
        # my_subscriber
        my_subscriber_lidar
    DEP_DIRS
        "${THIRDPARTY_TOOLCHAIN_DEV_DEPS}/windows_runtime/bin/*.dll"
    )
