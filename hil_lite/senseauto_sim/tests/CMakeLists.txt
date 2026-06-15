cmake_minimum_required(VERSION 3.14)
project(rscl_sim_tests)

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


function(build_test_case CASE_FILE)
    
    get_filename_component(CaseName ${CASE_FILE} NAME_WE)
    add_executable(${CaseName} ${CASE_FILE})
 
    message(STATUS "test: ${CASE_FILE}")

    target_include_directories(${CaseName}
        SYSTEM PUBLIC
        include
        ${CMAKE_CURRENT_BINARY_DIR}
        ${3rdparty_includes}
        ${ADFramework_INCLUDE_DIRS}
        ${ADMsgIDL_INCLUDE_DIRS}
    )
    target_link_directories(${CaseName} 
    PUBLIC 
        ${ADMsgIDL_LIBRARY_DIRS}
    )
    target_link_libraries(${CaseName}
        PUBLIC
        ${ADFramework_LIBRARIES}
        ${3rdparty_libraries}
        ad_rscl_interface
        ${PROTO_LIBS}
    )
    set_property(TARGET ${CaseName} PROPERTY CXX_STANDARD 14)

endfunction()


file(GLOB_RECURSE TestCases *.cc)


foreach(TestCase IN LISTS TestCases)
    build_test_case(${TestCase})
endforeach()
