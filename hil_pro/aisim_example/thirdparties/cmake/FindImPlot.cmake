
if (NOT IMPLOT_INCLUDE_DIRS OR NOT IMPLOT_LIBRARIES)
    include(FetchContent)
    FetchContent_Declare(
        ImPlot
        GIT_REPOSITORY https://github.com/epezent/implot.git
        GIT_TAG v0.17
    )
    FetchContent_Populate(ImPlot)


    set(IMPLOT_INCLUDE_DIRS "${implot_SOURCE_DIR}")
    set(IMPLOT_LIBRARIES ImPlot)
endif()


if (NOT TARGET ImPlot)
    find_package(imgui CONFIG REQUIRED)

    add_library(ImPlot STATIC
        ${implot_SOURCE_DIR}/implot.cpp
        ${implot_SOURCE_DIR}/implot_items.cpp
    )
    target_include_directories(ImPlot
        PUBLIC
            ${implot_SOURCE_DIR}
    )
    target_link_libraries(ImPlot
        PUBLIC
            imgui::imgui
    )

    add_library(ImPlot::implot ALIAS ImPlot)
endif()


set(IMPLOT_VERSION "v0.17")


include(FindPackageHandleStandardArgs)
find_package_handle_standard_args(ImPlot DEFAULT_MSG IMPLOT_LIBRARIES IMPLOT_INCLUDE_DIRS)
