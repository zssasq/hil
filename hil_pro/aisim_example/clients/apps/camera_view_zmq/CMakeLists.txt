
find_package(SDL2 CONFIG REQUIRED)
find_package(imgui CONFIG REQUIRED)
find_package(glm CONFIG REQUIRED)
find_package(Threads)
find_package(Ffmpeg REQUIRED)

find_package(ADRscl REQUIRED)

find_package(PkgConfig REQUIRED)
pkg_check_modules(GTK REQUIRED gtk+-2.0)


project(camera_view_zmq)

set (CAMERA_VIEW_SRCS
    main.cc
)
add_executable(${PROJECT_NAME} ${CAMERA_VIEW_SRCS})

target_include_directories(camera_view_zmq PRIVATE 
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${FFMPEG_INCLUDE_DIRS}
    # ${ADRscl_INCLUDE_DIRS}
    ${SENSEAUTO_3RD_INCLUDE_DIRS}
)

target_link_directories(${PROJECT_NAME} PRIVATE
    ${SENSEAUTO_3RD_LIBRARY_DIRS}
)
target_link_libraries(${PROJECT_NAME} PRIVATE
    hil_common
    ${FFMPEG_LIBRARIES} ${OPENCV_LIBRARIES} ${TURBOJPEG_LIBRARIES}
    ${CMAKE_DL_LIBS} Threads::Threads glog ${fmt_LIBRARIES}  swscale
    ${GTK_LIBRARIES}
)


aimsim_set_target_output_runtime_directory(${PROJECT_NAME} ${AIMSIM_TOOLCHAIN_PLUGIN_RELATIVE_ROOT}/clients/bin)

install(TARGETS ${PROJECT_NAME}
    EXPORT ${AISIM_EXPORT_NAME}
    RUNTIME DESTINATION ${AIMSIM_TOOLCHAIN_PLUGIN_INSTALL_PATH}/clients/bin
    COMPONENT ${AIMSIM_TOOLCHAIN_PLUGIN_SERVER_COMPONENT}
    LIBRARY DESTINATION ${AIMSIM_TOOLCHAIN_PLUGIN_INSTALL_PATH}/clients/lib
)
