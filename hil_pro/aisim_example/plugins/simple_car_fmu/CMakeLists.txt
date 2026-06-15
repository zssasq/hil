find_package(glm CONFIG REQUIRED)
project("aisim_simple_car_fmu")

set(SRC
    src/fmi2_simple_car.cpp
    src/simple_car.h
    src/simple_car.cpp
    src/value_reference_ids.h
    )

add_library(${PROJECT_NAME} SHARED ${SRC})

target_include_directories(${PROJECT_NAME}
    PRIVATE
        ${CMAKE_CURRENT_LIST_DIR}/src
)
target_link_libraries(${PROJECT_NAME}
    PRIVATE
        glm::glm
        fmi2_interface
)
aimsim_set_target_output_directories(${PROJECT_NAME} ${AIMSIM_TOOLCHAIN_PLUGIN_RELATIVE_ROOT})
aimsim_set_ide_folder(${PROJECT_NAME})

include(../../thirdparties/FMI2/fmiplatform.cmake)
fmi_platform(FMI_PLATFORM)

set(FMU_FOLDER $<TARGET_FILE_DIR:${PROJECT_NAME}>/fmu)

set(FMU_SOURCE_FILES
${CMAKE_CURRENT_LIST_DIR}/modelDescription.xml
)

## cleanup and folder structure creation
add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD COMMAND ${CMAKE_COMMAND} -E remove_directory ${FMU_FOLDER})
add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD COMMAND ${CMAKE_COMMAND} -E make_directory
    "${FMU_FOLDER}"
    "${FMU_FOLDER}/resources"
    "${FMU_FOLDER}/binaries/${FMI_PLATFORM}")


    add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD COMMAND ${CMAKE_COMMAND} -E copy_if_different
    $<TARGET_FILE:${PROJECT_NAME}> "${FMU_FOLDER}/binaries/${FMI_PLATFORM}/$<TARGET_FILE_BASE_NAME:${PROJECT_NAME}>.$<IF:$<PLATFORM_ID:Linux>,so,dll>")


foreach(iter ${FMU_SOURCE_FILES})
    get_filename_component(filename ${iter} NAME)
    add_custom_command(TARGET ${PROJECT_NAME} DEPENDS "${iter}" POST_BUILD COMMAND ${CMAKE_COMMAND} -E copy_if_different ${iter} "${FMU_FOLDER}/${filename}")
endforeach()

set(FMU_FILE_OUTPUT $<TARGET_FILE_DIR:${PROJECT_NAME}>/${PROJECT_NAME}.fmu)

# remove fmu
add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD COMMAND ${CMAKE_COMMAND} -E remove -f ${FMU_FILE_OUTPUT})

# create new fmu
list(APPEND files
resources
binaries
modelDescription.xml
)

add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD COMMAND ${CMAKE_COMMAND} -E chdir ${FMU_FOLDER} cmake -E tar cfv ${FMU_FILE_OUTPUT} "--format=zip" ${files})

if(WIN32)
    set(BINARY_FOLDER "bin")
else()
    set(BINARY_FOLDER "lib")
endif()

install(FILES
    ${FMU_FILE_OUTPUT}
    DESTINATION ${AIMSIM_TOOLCHAIN_PLUGIN_INSTALL_PATH}/${BINARY_FOLDER}
    COMPONENT ${AIMSIM_TOOLCHAIN_PLUGIN_SERVER_COMPONENT}
)