find_program(DOXYGEN_BIN doxygen)

if(DOXYGEN_BIN)
    message("Doxygen found: ${CURRENT_DOXYGEN_BIN}")

    set(DOXY_DEST ${PROJECT_BINARY_DIR}/doxygen_doc)

    set(DOXYGEN_IN ${CMAKE_CURRENT_SOURCE_DIR}/doxygen_config.in)
    set(DOXYGEN_OUT ${CMAKE_CURRENT_BINARY_DIR}/doxygen_config)
    # request to configure the file
    configure_file(${DOXYGEN_IN} ${DOXYGEN_OUT} @ONLY)

    message("${DOXYGEN_BIN} ${DOXYGEN_OUT}")
    message("${PROJECT_SOURCE_DIR}")

    add_custom_target(${PROJECT_NAME}_doxygen ALL
        COMMAND ${DOXYGEN_BIN} ${DOXYGEN_OUT}
        WORKING_DIRECTORY ${PROJECT_SOURCE_DIR}
        SOURCES ${DOXYGEN_IN}
        )

    set_target_properties(${PROJECT_NAME}_doxygen PROPERTIES FOLDER toolchains/example_toolchain/doxygen)

    message("Example Toolchain doxygen documentation generated to: ${DOXY_DEST}")

    #TODO CPackk Install

else()
    message(WARNING "doxygen was not found, Example Toolchain documentation won't be generated!!!")
endif()
