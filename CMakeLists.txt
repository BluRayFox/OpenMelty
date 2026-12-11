cmake_minimum_required(VERSION 3.20)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

project(narcEngine CXX)

file(GLOB_RECURSE SOURCES CONFIGURE_DEPENDS 
    "${CMAKE_CURRENT_SOURCE_DIR}/engine/src/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/tools/src/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/game/src/*.cpp"
)

add_executable(narcEngine ${SOURCES})

target_include_directories(narcEngine PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/engine/include"
    "${CMAKE_CURRENT_SOURCE_DIR}/game/include"
    "${CMAKE_CURRENT_SOURCE_DIR}/tools/include"
)
