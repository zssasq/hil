cmake_minimum_required(VERSION 3.14.0)
project(senseauto-sim)

release_conf_sense(${PROJECT_NAME})

set(CMAKE_CXX_STANDARD 14)

set(ROOT_DIR ${CMAKE_CURRENT_SOURCE_DIR})
message("-- ROOT_DIR: ${ROOT_DIR}")
include(CTest)
set(CATKIN_ENABLE_TESTING OFF)



include(cmake/toolchain.cmake)

# build modules
add_subdirectory(modules/rscl_sim_perception)
add_subdirectory(tests)


# ############
# #  CPack  ##
# ############
set(CPACK_GENERATOR "TGZ")
set(CPACK_PACKAGE_NAME ${PROJECT_NAME})
set(CPACK_PACKAGE_VERSION ${MODULE_VERSION})
set(CPACK_PACKAGE_CONTACT "shihongtao@senseauto.com")

set(CPACK_SET_DESTDIR ON)
set(CPACK_INSTALL_PREFIX ${CMAKE_INSTALL_PREFIX})

set(CPACK_DEBIAN_PACKAGE_SHLIBDEPS OFF)
set(CPACK_DEBIAN_FILE_NAME DEB-DEFAULT)

install(
    FILES
    ${CMAKE_CURRENT_SOURCE_DIR}/resource/tar_extra/postinstall.sh
    DESTINATION /
)

include(CPack)
