cmake_minimum_required(VERSION 3.25)

project(Forge
    VERSION 0.1.0
    DESCRIPTION "Real-Time AI Application Framework"
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)

include_directories(${CMAKE_SOURCE_DIR}/include)

if(WIN32)
    add_definitions(-DFORGE_PLATFORM_WINDOWS)
    add_definitions(-D_WIN32_WINNT=0x0A00) # Windows 10+
    add_definitions(-DNOMINMAX)             # Prevent Windows.h min/max macros
    add_definitions(-DWIN32_LEAN_AND_MEAN) # Reduce Window.h bloat
elseif(UNIX AND NOT APPLE)
    add_definitions(-DFORGE_PLATFORM_LINUX)
elseif(APPLE)
    add_definitions(-DFORGE_PLATFORM_MACOS)
endif()

add_subdirectory(src)

option(FORGE_BUILD_TESTS "Build tests" ON)
if(FORGE_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()