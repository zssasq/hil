cmake_minimum_required(VERSION 3.20)

set(CMAKE_FIND_PACKAGE_PREFER_CONFIG ON)

if (NOT INTERNAL_BUILD)
  include(FetchContent)

  set(SDK_URI "" CACHE STRING "Location of the aiSim SDK package.")
  if(SDK_URI STREQUAL "")
      message(FATAL_ERROR "Please, set up the aiSim SDK location. This is an URI, a compressed file that started by http:// or file://. e.g.: cmake -DSDK_URI=file://xyz-sdk.tar.xz...")
  endif()

  FetchContent_Populate(aisim_sdk
    URL ${SDK_URI}
    QUIET)

  # To force linking to Release
  set(CMAKE_MAP_IMPORTED_CONFIG_RELWITHDEBINFO "RelWithDebInfo;Release")
  set(CMAKE_MAP_IMPORTED_CONFIG_DEBUG "Debug;RelWithDebInfo;Release")
  if(WIN32)
      set(AIMOTIVE_ROOT_PATH ${aisim_sdk_SOURCE_DIR})
      file(GLOB target_dirs ${AIMOTIVE_ROOT_PATH}/ai?im-*)
      file(GLOB toolchain_target_dirs ${AIMOTIVE_ROOT_PATH}/toolchains/tc_core-*)
      string(REGEX REPLACE ".*aisim-" "" AISIM_VERSION ${target_dirs})

      list(APPEND CMAKE_PREFIX_PATH ${target_dirs})
      list(APPEND CMAKE_PREFIX_PATH ${toolchain_target_dirs})
      set(CMAKE_TOOLCHAIN_FILE ${target_dirs}/lib/cmake/aisim/toolchain.cmake)
  else()
      set(AIMOTIVE_ROOT_PATH ${aisim_sdk_SOURCE_DIR}/opt/aiMotive)
      file(GLOB target_dirs ${AIMOTIVE_ROOT_PATH}/ai?im-*)
      file(GLOB toolchain_target_dirs ${AIMOTIVE_ROOT_PATH}/toolchains/tc_core-*)
      string(REGEX REPLACE ".*aisim-" "" AISIM_VERSION ${target_dirs})

      list(APPEND CMAKE_PREFIX_PATH ${target_dirs})
      list(APPEND CMAKE_PREFIX_PATH ${toolchain_target_dirs})
      set(CMAKE_TOOLCHAIN_FILE ${target_dirs}/lib/cmake/aisim/toolchain.cmake)
  endif()

  if(WIN32)
      set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} /EHsc /bigobj /MP")
  endif()
endif()

# set(SENSEAUTO_DEV_ROOT /opt/senseauto)
message(STATUS "CXX_FLAGS: ${CMAKE_CXX_FLAGS_DEBUG}")
set(CMAKE_CXX_FLAGS_DEBUG "-g3")

# user options
option(ENABLE_TOOLS "Enable the debug or analysis tools" OFF)

list(APPEND CMAKE_MODULE_PATH "${CMAKE_SOURCE_DIR}/cmake")
list(APPEND CMAKE_MODULE_PATH "${CMAKE_SOURCE_DIR}/thirdparties/cmake")

set(CMAKE_POSITION_INDEPENDENT_CODE ON)

message(STATUS "build dir: ${CMAKE_BINARY_DIR}")
message(STATUS "project source dir: ${PROJECT_SOURCE_DIR}")



project(toolchain_example VERSION 1.0.0)

set(BUILD_TESTING 1)

add_compile_definitions(EXAMPLE_TOOLCHAIN_NAME="${PROJECT_NAME}")
add_compile_definitions(EXAMPLE_TOOLCHAIN_VERSION="${PROJECT_VERSION}")

if(BUILD_TESTING)
    enable_testing()
endif()


set(BUILDTOOLS_TARGET_PLATFORM "x86_64")
find_package(ADBuildTools REQUIRED)
include(cmake/toolchain.cmake)

if(CMAKE_BUILD_TYPE STREQUAL "Debug")
    add_compile_options(-g -O0)
elseif(CMAKE_BUILD_TYPE STREQUAL "RelWithDebInfo")
    add_compile_options(-O2 -g)
endif()

# keep this ordering
add_subdirectory(thirdparties)
add_subdirectory(libs)

add_subdirectory(plugins)
add_subdirectory(clients)
# add_subdirectory(doxygen)
# add_subdirectory(tros_examples)



set(CPACK_PACKAGE_VERSION "${toolchain_example_VERSION}")
set(CPACK_PACKAGE_VENDOR aiMotive)

set(CPACK_PACKAGE_HOMEPAGE_URL "https://aimotive.com/aisim")

if (LINUX)
    set(CPACK_INSTALL_DEFAULT_DIRECTORY_PERMISSIONS
        OWNER_READ OWNER_WRITE OWNER_EXECUTE
        GROUP_READ GROUP_EXECUTE
        WORLD_READ WORLD_EXECUTE
        )
    set(CPACK_PACKAGING_INSTALL_PREFIX "/")
    set(CPACK_GENERATOR DEB)
    set(CPACK_DEBIAN_PACKAGE_MAINTAINER "AiMotive")
else()
    set(CPACK_NSIS_DISPLAY_NAME "Example toolchain for AiSim")
    set(CPACK_GENERATOR ZIP)
endif()

block(SCOPE_FOR VARIABLES)
    set(CPACK_OUTPUT_CONFIG_FILE CPackConfig_clients.cmake)

    # override here if non default generator is to be used
    # set(CPACK_GENERATOR DEB)

    set(CPACK_PACKAGE_NAME toolchain_example_clients)
    set(CPACK_PACKAGE_FILE_NAME toolchain_example_clients-${PROJECT_VERSION}-${CMAKE_SYSTEM_NAME})
    set(CPACK_PACKAGE_DESCRIPTION "Client binaries")
    set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "Example toolchain client binaries")
    set(CPACK_STRIP_FILES ON)

    set(CPACK_INSTALL_CMAKE_PROJECTS
        "${CMAKE_BINARY_DIR};toolchain_example;toolchain_example_client;/"
    )

    include(CPack)
endblock()

block(SCOPE_FOR VARIABLES)
    set(CPACK_OUTPUT_CONFIG_FILE CPackConfig_plugins.cmake)
    set(CPACK_DEBIAN_PACKAGE_CONTROL_EXTRA "${CMAKE_SOURCE_DIR}/cmake/postinst;${CMAKE_SOURCE_DIR}/cmake/postrm")

    # override here if non default generator is to be used
    # set(CPACK_GENERATOR DEB)

    set(CPACK_PACKAGE_NAME toolchain_example_plugins)
    set(CPACK_PACKAGE_FILE_NAME toolchain_example_plugins-${PROJECT_VERSION}-${CMAKE_SYSTEM_NAME})
    set(CPACK_PACKAGE_DESCRIPTION "Server side plugins")
    set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "Example toolchain server plugins")
    set(CPACK_STRIP_FILES ON)

    set(CPACK_INSTALL_CMAKE_PROJECTS
        "${CMAKE_BINARY_DIR};toolchain_example;toolchain_example_plugin;/"
    )

    set(CPACK_SOURCE_PACKAGE_FILE_NAME toolchain_example_src-${PROJECT_VERSION})
    set(CPACK_SOURCE_GENERATOR ZIP)
    set(CPACK_SOURCE_INSTALLED_DIRECTORIES "${CMAKE_CURRENT_SOURCE_DIR};/")
    include(CPack)
endblock()


message(STATUS "C++ Standard: ${CMAKE_CXX_STANDARD}")
