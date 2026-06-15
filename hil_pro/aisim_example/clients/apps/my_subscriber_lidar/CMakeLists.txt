add_toolchain_client(
        my_subscriber_lidar
    SOURCES
        my_subscriber.cpp
        lidar_client.cpp
        lidar_utils.cpp
        crc32.cpp
        
    LINK_LIBRARIES
        tc_core::runner_application
        toolchain_example::client_sdk
        hil_common
)




add_executable(test_crc
test.cpp
lidar_utils.cpp
crc32.cpp
)

target_include_directories(test_encoder PRIVATE 
    ${CMAKE_CURRENT_SOURCE_DIR}
)