find_package(SDL2 CONFIG REQUIRED)
# find_package(imgui CONFIG REQUIRED)
find_package(glm CONFIG REQUIRED)
find_package(Threads)
find_package(Eigen3 REQUIRED)
find_package(ImPlot REQUIRED)
find_package(TBB REQUIRED)


project("hil_client_thor")

function(collect_source_files_without_prefix OUTPUT_VAR)
    set(OUT_FILES "")
    set(PREFIX_TO_REMOVE "${CMAKE_CURRENT_SOURCE_DIR}/")
    foreach(DIRECTORY_PATH ${ARGN})
        if(EXISTS ${DIRECTORY_PATH})
            file(GLOB_RECURSE CC_FILES "${DIRECTORY_PATH}/*.cc" "${DIRECTORY_PATH}/*.cpp")
            foreach(FILE ${CC_FILES})
                get_filename_component(FULL_PATH ${FILE} REALPATH)
                string(REPLACE "${PREFIX_TO_REMOVE}" "" FILE_WITHOUT_PREFIX ${FULL_PATH})
                list(APPEND OUT_FILES ${FILE_WITHOUT_PREFIX})
            endforeach()
        else()
            message(WARNING "Directory ${DIRECTORY_PATH} does not exist!")
        endif()
    endforeach()
    set(${OUTPUT_VAR} ${OUT_FILES} PARENT_SCOPE)
endfunction()

collect_source_files_without_prefix(CPP_SOURCES 
    "${CMAKE_CURRENT_SOURCE_DIR}/common"
    "${CMAKE_CURRENT_SOURCE_DIR}/components"
    "${CMAKE_CURRENT_SOURCE_DIR}/sensors"
)


add_toolchain_client(
        ${PROJECT_NAME}
    SOURCES
        my_subscriber.cpp
        GUIModel.cpp
        ${CPP_SOURCES}

    INCLUDE_DIRECTORIES
        ${imgui_INCLUDE_DIR}/../res/bindings
        ${CMAKE_CURRENT_SOURCE_DIR}
        ${asio_SOURCE_DIR}/include
        

    LINK_LIBRARIES
        hil_common
        tc_core::runner_application
        toolchain_example::client_sdk
        SDL2::SDL2-static
        SDL2::SDL2main
        ImPlot::implot
        glm::glm
        Eigen3::Eigen
        TBB::tbb
        ad_sensor_capnp
        perception_capnp
        ad_gac_capnp
)


target_sources(${PROJECT_NAME} PUBLIC
    ${imgui_INCLUDE_DIR}/../res/bindings/imgui_impl_sdl2.cpp
    ${imgui_INCLUDE_DIR}/../res/bindings/imgui_impl_sdlrenderer2.cpp
)

set_source_files_properties(
    ${imgui_INCLUDE_DIR}/../res/bindings/imgui_impl_sdl2.cpp
    ${imgui_INCLUDE_DIR}/../res/bindings/imgui_impl_sdlrenderer2.cpp
    PROPERTIES COMPILE_FLAGS "-w")
