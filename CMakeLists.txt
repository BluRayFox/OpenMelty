cmake_minimum_required(VERSION 3.20)
project(OpenMelty CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Without a build type nothing is optimized.
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

# pspdev
if(PSP)
    set(PlatformTarget "PSP" CACHE STRING "Target platform" FORCE)
else()
    set(PlatformTarget "Linux" CACHE STRING "Target platform")
endif()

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

add_executable(OpenMelty ${SOURCES} ${PLATFORM_SOURCES})

target_include_directories(OpenMelty PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/engine/include"
    "${CMAKE_CURRENT_SOURCE_DIR}/game/include"
    "${CMAKE_CURRENT_SOURCE_DIR}/tools/include"
)

# Platform dependencies
if(PSP)
    target_compile_options(OpenMelty PRIVATE -G0 -Wall -fno-exceptions -fno-rtti)

    target_link_libraries(OpenMelty PRIVATE
        pspgu
        pspge
        pspdisplay
        pspctrl
        pspaudio
        pspdebug
        psppower
    )

    create_pbp_file(
        TARGET OpenMelty
        ICON_PATH NULL
        BACKGROUND_PATH NULL
        PREVIEW_PATH NULL
        TITLE "OpenMelty"
    )
else()
    find_package(SDL2 REQUIRED)
    find_package(OpenGL REQUIRED)

    target_link_libraries(OpenMelty PRIVATE
        SDL2::SDL2
        OpenGL::GL
    )
endif()
