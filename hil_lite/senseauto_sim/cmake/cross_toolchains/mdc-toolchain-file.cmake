set(BUILDTOOLS_TARGET_PLATFORM "mdc")
find_package(ADBuildTools REQUIRED)

#######################
#    Project Config
#######################
set(WITH_MDC ON)
set(AD_CROSS_COMPILE ON)
set(CUDA_ENABLED OFF)
set(ENABLE_RECTIFY OFF)
set(NV_JETSON_FEATURE OFF)
set(ENABLE_Tztek OFF)
set(ENABLE_Pylon OFF)
set(ENABLE_GSTREAMER OFF)
set(WITH_SENSOR_EVAL ON)
set(NATIVE_ARCH_FLAG_SUPPORT OFF)
set(PLATFORM_NAME "aarch64_ub18_clang")

set(CPACK_DEBIAN_PACKAGE_DEPENDS "senseauto-msgs")

message("-- Building mdc aarch64 deb...")