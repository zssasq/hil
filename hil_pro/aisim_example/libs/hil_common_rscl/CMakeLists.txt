cmake_minimum_required(VERSION 3.20)

project("hil_common")

find_package_sense(ADMsgIDL REQUIRED)

# ADFramework
find_package_sense(ADFramework REQUIRED COMPONENTS ad_utils ad_log ad_time ad_rscl)
# trick: "hil_common" requires target "ad_rscl_interface" that is not in any export set
install(TARGETS ad_rscl_interface
    EXPORT ${AISIM_EXPORT_NAME}
    RUNTIME DESTINATION ${AIMSIM_TOOLCHAIN_PLUGIN_INSTALL_PATH}/bin
    COMPONENT ${AIMSIM_TOOLCHAIN_PLUGIN_SERVER_COMPONENT}
    LIBRARY DESTINATION ${AIMSIM_TOOLCHAIN_PLUGIN_INSTALL_PATH}/lib
)

list(APPEND 3RDPARTY_SHARED_DEPS ffmpeg opencv)

find_3rdparty_package(
    HAS_ROOT_INCLUDE
    HEADER 3rdparty_includes
    LIBRARIES 3rdparty_libraries
    STATIC_DEPS 3RDPARTY_STATIC_DEPS
    SHARED_DEPS 3RDPARTY_SHARED_DEPS
)
set(OpenCV_DIR "${PATH_SOURCE_3RDPARTY}/opencv/lib/cmake/opencv4")
find_package_sense(OpenCV REQUIRED)

set(FFMpeg_ROOT "${PATH_SOURCE_3RDPARTY}/ffmpeg")
find_package_sense(FFMpeg REQUIRED)


set(PROJECT_INCLUDE_DIR ${CMAKE_CURRENT_SOURCE_DIR}/include)
set(PROJECT_SOURCE_DIR ${CMAKE_CURRENT_SOURCE_DIR}/src)

file(GLOB_RECURSE CPP_SOURCES "${PROJECT_SOURCE_DIR}/*.cc" "${PROJECT_SOURCE_DIR}/*.cpp")

add_library(${PROJECT_NAME} STATIC ${CPP_SOURCES})

target_include_directories(${PROJECT_NAME}
    # PRIVATE 
    #     ${3rdparty_includes}
    #     ${ADFramework_INCLUDE_DIRS}
    #     ${ADMsgIDL_INCLUDE_DIRS}

    PUBLIC
        ${3rdparty_includes}
        ${ADFramework_INCLUDE_DIRS}
        ${ADMsgIDL_INCLUDE_DIRS}
        ${OpenCV_INCLUDE_DIRS}
        $<BUILD_INTERFACE:${PROJECT_INCLUDE_DIR}>
        $<INSTALL_INTERFACE:${AIMSIM_TOOLCHAIN_PLUGIN_INSTALL_PATH}/sdk/include>
)


target_link_directories(${PROJECT_NAME}
    PUBLIC
        ${ADMsgIDL_LIBRARY_DIRS}
        ${ADFramework_LIBRARY_DIRS}
)

target_link_libraries(${PROJECT_NAME}
    PRIVATE 
        # ${OPENCV_LIBRARIES} 
        ${fmt_LIBRARIES}
        glog
        zmq
        
    PUBLIC 
        ${ADFramework_LIBRARIES}
        ${FFMPEG_LIBS}
        ${OpenCV_LIBS}
        
)


aimsim_set_target_output_directories(${PROJECT_NAME} ${AIMSIM_TOOLCHAIN_PLUGIN_RELATIVE_ROOT})

install(TARGETS ${PROJECT_NAME}
    EXPORT ${AISIM_EXPORT_NAME}
    RUNTIME DESTINATION ${AIMSIM_TOOLCHAIN_PLUGIN_INSTALL_PATH}/bin
    COMPONENT ${AIMSIM_TOOLCHAIN_PLUGIN_SERVER_COMPONENT}
    LIBRARY DESTINATION ${AIMSIM_TOOLCHAIN_PLUGIN_INSTALL_PATH}/lib
)

install(DIRECTORY ${PROJECT_INCLUDE_DIR}
    DESTINATION ${AIMSIM_TOOLCHAIN_PLUGIN_INSTALL_PATH}/sdk
    COMPONENT ${AIMSIM_TOOLCHAIN_PLUGIN_SERVER_COMPONENT}
)


# example
# test_encoder
add_executable(test_encoder tests/codec_example.cc)
target_include_directories(test_encoder PRIVATE 
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${FFMPEG_INCLUDE_DIRS}    
)

target_link_libraries(test_encoder PRIVATE 
    hil_common
)

# publish_example
add_executable(publish_example tests/publish_example.cc)

target_link_libraries(publish_example PRIVATE
    hil_common
    ad_sensor_capnp
)
