add_toolchain_client(
        my_subscriber_bak
    SOURCES
        my_subscriber.cpp
    LINK_LIBRARIES
        tc_core::runner_application
        toolchain_example::client_sdk
)
