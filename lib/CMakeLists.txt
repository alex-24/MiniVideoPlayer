cmake_minimum_required(VERSION 3.20)
project(MiniVideoPlayer LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_library(minivp STATIC
        src/OutputFrame.cpp
        src/VideoProcessor.cpp
        src/internal/PlaybackClock.cpp
        src/internal/FrameQueue.cpp
        src/internal/FfmpegDecoder.cpp
)

target_include_directories(minivp
        PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
        PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src
        /opt/homebrew/include # todo: support cross platform compilation ?
)

find_package(PkgConfig REQUIRED)
pkg_check_modules(FFMPEG REQUIRED IMPORTED_TARGET
        libavcodec libavformat libavutil libswscale libswresample
)

target_link_libraries(minivp PRIVATE PkgConfig::FFMPEG)

option(MINIVP_BUILD_CLI "Build the minivp CLI demo" ON)

if (MINIVP_BUILD_CLI)
    add_executable(minivp_cli
            main.cpp
    )
    target_link_libraries(minivp_cli PRIVATE minivp)
endif()
