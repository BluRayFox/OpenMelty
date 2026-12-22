cmake_minimum_required(VERSION 3.20)
project(narcEngine CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(PlatformTarget "Linux" CACHE STRING "Target platform")
set(PLATFORM_DIR "${CMAKE_CURRENT_SOURCE_DIR}/engine/src/Platform/${PlatformTarget}")

file(GLOB_RECURSE SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/engine/src/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/tools/src/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/game/src/*.cpp"
)
list(FILTER SOURCES EXCLUDE REGEX "/engine/src/Platform/")

file(GLOB_RECURSE PLATFORM_SOURCES CONFIGURE_DEPENDS "${PLATFORM_DIR}/*.cpp")
if(NOT PLATFORM_SOURCES)
    message(FATAL_ERROR "No platform sources in ${PLATFORM_DIR}")
endif()

add_executable(narcEngine ${SOURCES} ${PLATFORM_SOURCES})

target_include_directories(narcEngine PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/engine/include"
    "${CMAKE_CURRENT_SOURCE_DIR}/game/include"
    "${CMAKE_CURRENT_SOURCE_DIR}/tools/include"
)