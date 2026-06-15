set(BUILDTOOLS_TARGET_PLATFORM "x86_64")
find_package(ADBuildTools REQUIRED)

# ######################
# Project Config
# ###########

set(ENABLE_GSTREAMER OFF)
set(ENABLE_RECTIFY ON)
set(NATIVE_ARCH_FLAG_SUPPORT ON)

set(CPACK_DEBIAN_PACKAGE_DEPENDS "senseauto-msgs")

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

message("-- Building x86 deb...")
