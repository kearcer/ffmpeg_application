cmake_minimum_required(VERSION 3.20)
project(ffmpeg_starter LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(FFMPEG_ROOT "${CMAKE_SOURCE_DIR}/third_party/ffmpeg")
set(FFMPEG_INCLUDE_DIR "${FFMPEG_ROOT}/include")
set(FFMPEG_LIBRARY_DIR "${FFMPEG_ROOT}/lib")
file(GLOB FFMPEG_RUNTIME_DLLS "${FFMPEG_ROOT}/bin/*.dll")

function(configure_common_target target_name)
    target_compile_definitions(${target_name} PRIVATE
        UNICODE
        _UNICODE
        WIN32_LEAN_AND_MEAN
        NOMINMAX
    )

    if (MSVC)
        target_compile_options(${target_name} PRIVATE /W4 /EHsc /utf-8)
    else()
        target_compile_options(${target_name} PRIVATE -Wall -Wextra -Wpedantic)
    endif()
endfunction()

add_executable(ffmpeg_starter
    src/main.cpp
)

configure_common_target(ffmpeg_starter)

add_executable(ffmpeg_pipeline_demo
    src/pipeline_demo.cpp
    src/pipeline/ffmpeg_helpers.cpp
    src/pipeline/pipeline_logger.cpp
    src/pipeline/demuxer.cpp
    src/pipeline/decoder.cpp
    src/pipeline/encoder.cpp
    src/pipeline/frame_preprocessor.cpp
    src/pipeline/muxer.cpp
    src/pipeline/video_transcode_pipeline.cpp
)

configure_common_target(ffmpeg_pipeline_demo)
target_include_directories(ffmpeg_pipeline_demo PRIVATE "${CMAKE_SOURCE_DIR}/include")
target_include_directories(ffmpeg_pipeline_demo SYSTEM PRIVATE "${FFMPEG_INCLUDE_DIR}")
target_link_directories(ffmpeg_pipeline_demo PRIVATE "${FFMPEG_LIBRARY_DIR}")
target_link_libraries(ffmpeg_pipeline_demo PRIVATE
    avformat
    avcodec
    avutil
    swscale
)

if (WIN32 AND FFMPEG_RUNTIME_DLLS)
    add_custom_command(TARGET ffmpeg_pipeline_demo POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            ${FFMPEG_RUNTIME_DLLS}
            $<TARGET_FILE_DIR:ffmpeg_pipeline_demo>
        COMMAND_EXPAND_LISTS
    )
endif()
