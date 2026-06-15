set(BUILDTOOLS_TARGET_PLATFORM "xavier")
find_package(ADBuildTools REQUIRED)

# ######################
# Project Config
# ######################
set(ENABLE_MDC_90L ON)
set(NV_JETSON_FEATURE ON)
set(ENABLE_Tztek ON)
set(ENABLE_Pylon OFF)
set(ENABLE_GSTREAMER ON)
set(CUDA_ENABLED ON)


set(SOFT_SENSOR_MODIFY_TIME ON)
set(WITH_SENSOR_EVAL ON)
set(ENABLE_RECTIFY ON)
set(NATIVE_ARCH_FLAG_SUPPORT OFF)

set(CPACK_DEBIAN_PACKAGE_DEPENDS "senseauto-msgs")

if(ENABLE_MDC_90L)
    add_definitions(-DENABLE_MDC_90L)
endif()

if(NV_JETSON_FEATURE)
    add_definitions(-DNV_JETSON_FEATURE)
endif()

if(ENABLE_Tztek)
    add_definitions(-DENABLE_Tztek)
endif()

if(ENABLE_Pylon)
    add_definitions(-DENABLE_Pylon)
endif()

if(WITH_SENSOR_EVAL)
    add_definitions(-DSENSOR_EVAL)
endif()

if(ENABLE_RECTIFY)
    add_definitions(-DENABLE_RECTIFY)
endif()

if(CMAKE_SYSTEM_PROCESSOR MATCHES i.86 OR BUILD_I386)
    set(PLATFORM_NAME x86)
elseif(CMAKE_SYSTEM_PROCESSOR MATCHES x86*)
    set(PLATFORM_NAME x86_64)
    add_definitions(-Dx86_64)
elseif(CMAKE_SYSTEM_PROCESSOR MATCHES armv7*)
    set(PLATFORM_NAME armv7)
elseif(CMAKE_SYSTEM_PROCESSOR MATCHES aarch64)
    set(PLATFORM_NAME aarch64)
endif()

message("-- Building xavier aarch64 deb...")
