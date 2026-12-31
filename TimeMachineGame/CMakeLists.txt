cmake_minimum_required(VERSION 3.20)

project(TimeMachineGame LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)

set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)

FetchContent_Declare(
    raylib
    URL https://github.com/raysan5/raylib/archive/refs/tags/6.0.tar.gz
    DOWNLOAD_EXTRACT_TIMESTAMP OFF
)

FetchContent_MakeAvailable(raylib)

add_executable(TimeMachineGame main.cpp)

target_link_libraries(TimeMachineGame PRIVATE raylib)

add_executable(shore trilobite_shore.cpp)
target_link_libraries(shore PRIVATE raylib)