if (NOT EXISTS ${VideoCodec_ROOT})
    message(WARNING "Must support exists VideoCodec_ROOT:${VideoCodec_ROOT}")
endif(NOT EXISTS ${VideoCodec_ROOT})


message(STATUS "VideoCode_ROOT: ${VideoCodec_ROOT}")

set(VIDEOCODEC_VERSION "v13.0.37")


add_library(VideoCodec SHARED IMPORTED)

find_library(LIBRARY_CUVID nvcuvid
        HINTS
            $ENV{VideoCodec_ROOT}/lib/
            ${VideoCodec_ROOT}/lib/
        NO_DEFAULT_PATH)

find_library(LIBRARY_ENCODE nvidia-encode
        HINTS
            $ENV{VideoCodec_ROOT}/lib/
            ${VideoCodec_ROOT}/lib/
        NO_DEFAULT_PATH)


set_property(TARGET VideoCodec APPEND PROPERTY IMPORTED_CONFIGURATIONS RELEASE)
set_target_properties(VideoCodec PROPERTIES
    INTERFACE_INCLUDE_DIRECTORIES "${VideoCodec_ROOT}/include"
    IMPORTED_LINK_INTERFACE_LANGUAGES_RELEASE "C;CXX"
    IMPORTED_LOCATION_RELEASE "${LIBRARY_CUVID}"
)



