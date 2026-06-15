message(STATUS "Custom Find Protobuf")


set(Protobuf_VERSION "v3.14.0")

set(PROTOBUF_ROOT "/opt/senseauto_active/senseauto-3rdparty/3rdparty/protobuf/" CACHE PATH "Path to protobuf installation")

if (NOT PROTOBUF_ROOT AND DEFINED ENV{PROTOBUF_ROOT})
    set(PROTOBUF_ROOT $ENV{PROTOBUF_ROOT})
endif()

message(STATUS "Protobuf root: ${PROTOBUF_ROOT}")



find_path(PROTOBUF_INCLUDE_DIR
    NAMES google/protobuf/descriptor.h
    PATHS
        ${PROTOBUF_ROOT}/include
    NO_DEFAULT_PATH
)

find_library(PROTOBUF_LIBRARY
    NAMES protobuf
    PATHS
        ${PROTOBUF_ROOT}/lib
        ${PROTOBUF_ROOT}/lib64
    NO_DEFAULT_PATH
)


include(FindPackageHandleStandardArgs)
find_package_handle_standard_args(Protobuf
    REQUIRED_VARS PROTOBUF_LIBRARY PROTOBUF_INCLUDE_DIR
    FAIL_MESSAGE "Protobuf not found. Please set PROTOBUF_ROOT or install Protobuf."
)

if (PROTOBUF_FOUND)
    set(PROTOBUF_LIBRARIES ${PROTOBUF_LIBRARY})
    set(PROTOBUF_INCLUDE_DIRS ${PROTOBUF_INCLUDE_DIR})
endif()

if (PROTOBUF_FOUND AND NOT TARGET Protobuf::Protobuf)
    add_library(Protobuf::Protobuf UNKNOWN IMPORTED)
    set_target_properties(Protobuf::Protobuf PROPERTIES
        IMPORTED_LOCATION "${PROTOBUF_LIBRARY}"
        INTERFACE_INCLUDE_DIRECTORIES "${PROTOBUF_INCLUDE_DIR}"
    )
endif()

message(STATUS "Protobuf include dir: ${PROTOBUF_INCLUDE_DIR}")
message(STATUS "Protobuf library: ${PROTOBUF_LIBRARY}")
