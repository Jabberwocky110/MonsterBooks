cmake_minimum_required(VERSION 3.16)

project(MonsterBooks LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Disable unnecessary NanoPDF features
set(NANOPDF_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(NANOPDF_BUILD_MCP OFF CACHE BOOL "" FORCE)
set(NANOPDF_USE_LIGHTVG OFF CACHE BOOL "" FORCE)
set(NANOPDF_USE_FPNGE OFF CACHE BOOL "" FORCE)

# Build NanoPDF as part of our project
add_subdirectory(nanopdf-main)

# Build our test program
add_executable(story
    Project3Story.cpp
    test.cpp
)

target_include_directories(story PRIVATE
    nanopdf-main/src
)

# Link NanoPDF to our program
target_link_libraries(story PRIVATE nanopdf)