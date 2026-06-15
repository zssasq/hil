set(BUILDTOOLS_TARGET_PLATFORM "j6e")
find_package(ADBuildTools REQUIRED)

#######################
#    Project Config
#######################
#include("${CMAKE_CURRENT_LIST_DIR}/../default_options.cmake")

set(CMAKE_INSTALL_PREFIX "/opt/senseauto/tmp/senseauto-sensors/")
set(CMAKE_PREFIX_PATH "/opt/senseauto_active/senseauto-3rdparty/3rdparty")
# set(PATH_SOURCE_3RDPARTY "/opt/senseauto_active/senseauto-3rdparty/active/3rdparty")

# platform&compiler related feature
set(PLATFORM_NAME "aarch64_gac_j5")
set(AD_CROSS_COMPILE ON)
set(CXXSTD_FSLIB "stdc++fs")

# ######################
# Project Config
# ######################
set(CUDA_DISABLED ON)
set(NV_JETSON_FEATURE OFF)
set(ENABLE_Tztek OFF)
set(ENABLE_Pylon OFF)
set(ENABLE_GSTREAMER ON)

set(SOFT_SENSOR_MODIFY_TIME OFF)
set(WITH_SENSOR_EVAL OFF)
set(ENABLE_RECTIFY OFF)
set(NATIVE_ARCH_FLAG_SUPPORT OFF)
set(OPENCV_ENABLED ON)
set(CAMERA_ONLY ON)
set(ENABLE_OBU OFF)
set(ENABLE_REPLAYER OFF)
set(ENABLE_RECPARSER OFF)
set(ENABLE_RECORD OFF)
set(ENABLE_J5 ON)

set(USE_PYM_GDC OFF)
# set(OpenCV_DIR ${INTERNAL_3THIRD_LIB_PATH}/opencv4/lib64/cmake/opencv4)
#set(DISABLE_SYS_3RD_LIB ON)

set(CPACK_DEBIAN_PACKAGE_DEPENDS "senseauto-msgs")

if(CUDA_DISABLED)
    add_definitions(-DCUDA_DISABLED)
endif()

if(NV_JETSON_FEATURE)
    add_definitions(-DNV_JETSON_FEATURE)
endif()

if(ENABLE_J5)
    add_definitions(-DENABLE_J5)
    add_definitions(-DWITH_GAC_J5)
    set(WITH_GAC_J5 ON)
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

if(OPENCV_ENABLED)
    add_definitions(-DOPENCV_ENABLED)
endif()

if(USE_PYM_GDC)
    add_definitions(-DUSE_PYM_GDC)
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

#######################
#    Install Config
#######################
message("-- Building gac j5 ...")
