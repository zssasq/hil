if (NOT EXISTS ${FFMpeg_ROOT})
    message(WARNING "Must support exists FFMpeg_ROOT:${FFMpeg_ROOT}")
endif(NOT EXISTS ${FFMpeg_ROOT})

# list(INSERT CMAKE_LIBRARY_PATH 0 ${FFMpeg_ROOT}/lib)
# list(INSERT CMAKE_INCLUDE_PATH 0 ${FFMpeg_ROOT}/include)

function(find_ffmpeg_component _component)
    find_library(${_component}_library ${_component}
        HINTS
            $ENV{FFMpeg_ROOT}/lib/
            ${FFMpeg_ROOT}/lib/
            /usr/lib/x86_64-linux-gnu/
        NO_DEFAULT_PATH)
    find_path(${_component}_include_dir lib${_component}/${_component}.h
        HINTS
            $ENV{FFMpeg_ROOT}/include
            $ENV{FFMpeg_ROOT}/include/ffmpeg
            ${FFMpeg_ROOT}/include
            ${FFMpeg_ROOT}/include/ffmpeg
            /usr/include/x86_64-linux-gnu/
        NO_DEFAULT_PATH)
    
    message(STATUS "${_component}_library:${${_component}_library}")
    message(STATUS "${_component}_include_dir:${${_component}_include_dir}")

    if (NOT TARGET FFMpeg::${_component})
        add_library(FFMpeg::${_component} SHARED IMPORTED)
        set_target_properties(FFMpeg::${_component} PROPERTIES
            INTERFACE_COMPILE_FEATURES "cxx_std_11;c_std_11"
            INTERFACE_INCLUDE_DIRECTORIES "${${_component}_include_dir}"
            INTERFACE_LINK_LIBRARIES ""
            INTERFACE_SYSTEM_INCLUDE_DIRECTORIES "${${_component}_include_dir}"
        )
        set_property(TARGET FFMpeg::${_component} APPEND PROPERTY IMPORTED_CONFIGURATIONS RELEASE)
        set_target_properties(FFMpeg::${_component} PROPERTIES
            IMPORTED_LINK_INTERFACE_LANGUAGES_RELEASE "C;CXX"
            IMPORTED_LOCATION_RELEASE "${${_component}_library}"
        )
    endif(NOT TARGET FFMpeg::${_component})
endfunction(find_ffmpeg_component _component)

find_ffmpeg_component(avcodec)
find_ffmpeg_component(avdevice)
find_ffmpeg_component(avfilter)
find_ffmpeg_component(avformat)
find_ffmpeg_component(avutil)
find_ffmpeg_component(swscale)


list(APPEND FFMPEG_LIBS FFMpeg::avcodec FFMpeg::avdevice FFMpeg::avfilter FFMpeg::avformat FFMpeg::avutil FFMpeg::swscale)

message(STATUS "Using Ffmpeg, FFMpeg_ROOT: ${FFMpeg_ROOT},FFMPEG_LIBS: ${FFMPEG_LIBS}")
