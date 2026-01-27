cmake_minimum_required(VERSION 3.20)
project(sdl_interface)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)


add_subdirectory(
        ${CMAKE_CURRENT_SOURCE_DIR}/../../lib
        ${CMAKE_CURRENT_SOURCE_DIR}/minivp_build)

find_package(PkgConfig REQUIRED)
pkg_check_modules(SDL2 REQUIRED IMPORTED_TARGET sdl2)

add_executable(sdl_interface
        main.cpp)


target_include_directories(sdl_interface PRIVATE
        ${SDL2_INCLUDE_DIRS}
)

target_link_directories(sdl_interface PRIVATE
        ${SDL2_LIBRARY_DIRS}
)

target_link_libraries(sdl_interface PRIVATE
        minivp
        ${SDL2_LIBRARIES}
)

target_compile_options(sdl_interface PRIVATE
        ${SDL2_CFLAGS_OTHER}
)
