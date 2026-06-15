cmake_minimum_required(VERSION 3.14)
project(rscl_sim_perception)

find_package_sense(ADMsgIDL REQUIRED)

# ADFramework
find_package_sense(ADFramework REQUIRED COMPONENTS ad_utils ad_log ad_time ad_rscl)
link_directories(${ADFramework_LIBRARY_DIRS})


find_3rdparty_package(
    HAS_ROOT_INCLUDE
    HEADER 3rdparty_includes
    LIBRARIES 3rdparty_libraries
    STATIC_DEPS 3RDPARTY_STATIC_DEPS
    SHARED_DEPS 3RDPARTY_SHARED_DEPS
)

include_directories(
  ${CMAKE_CURRENT_SOURCE_DIR}
)

set(COMPONENT_NAME "${PROJECT_NAME}_component")
set(COMPONENT_SO_NAME "${COMPONENT_NAME}_so")

add_library(${COMPONENT_SO_NAME} SHARED
  src/sim_perception_component.cpp
  src/sim_perception_core.cpp)

target_include_directories(${COMPONENT_SO_NAME}
  SYSTEM PUBLIC
        include
        ${CMAKE_CURRENT_BINARY_DIR}
        ${3rdparty_includes}
        ${ADFramework_INCLUDE_DIRS}
        ${ADMsgIDL_INCLUDE_DIRS}
)
target_link_directories(${COMPONENT_SO_NAME} 
  PUBLIC 
        ${ADMsgIDL_LIBRARY_DIRS}
)
target_link_libraries(${COMPONENT_SO_NAME}
  PUBLIC
  ${ADFramework_LIBRARIES}
  ${3rdparty_libraries}
  ad_rscl_interface
  perception_capnp
  ad_gac_capnp
)
set_property(TARGET ${COMPONENT_SO_NAME} PROPERTY CXX_STANDARD 14)

#############
## Install ##
#############
file(GLOB_RECURSE DAGS resource/dag/*)
install_rscl_component_sense(
  COMPONENT_NAME ${PROJECT_NAME}
  COMPONENT_TARGET ${COMPONENT_SO_NAME}
  INSTALL_PREFIX ${RSCL_INSTALL_PREFIX}
  RESOURCE_DIR "resource/"
  DAGS ${DAGS}
)