add_toolchain_client(
        my_runner
    SOURCES
        my_runner.cpp
    LINK_LIBRARIES
        tc_core::runner_application
        toolchain_example::client_sdk
)
