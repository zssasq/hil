find_package(SDL2 CONFIG REQUIRED)
find_package(imgui CONFIG REQUIRED)
find_package(glm CONFIG REQUIRED)

add_toolchain_client(
        my_driver
    SOURCES
        my_driver.cpp

        algorithms/acc.h
        algorithms/cruise_control.h
        algorithms/driving_algorithm.h
        algorithms/lane_change.h
        algorithms/lane_keeping.h

    INCLUDE_DIRECTORIES
        ${imgui_INCLUDE_DIR}/../res/bindings

    LINK_LIBRARIES
        tc_core::runner_application
        toolchain_example::client_sdk

        SDL2::SDL2-static
        SDL2::SDL2main

        imgui::imgui
        glm::glm
    )

target_sources(my_driver PUBLIC
    ${imgui_INCLUDE_DIR}/../res/bindings/imgui_impl_sdl2.cpp
    ${imgui_INCLUDE_DIR}/../res/bindings/imgui_impl_sdlrenderer2.cpp
)

set_source_files_properties(
    ${imgui_INCLUDE_DIR}/../res/bindings/imgui_impl_sdl2.cpp
    ${imgui_INCLUDE_DIR}/../res/bindings/imgui_impl_sdlrenderer2.cpp
    PROPERTIES COMPILE_FLAGS "-w")
