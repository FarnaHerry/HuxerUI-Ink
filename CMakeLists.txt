cmake_minimum_required(VERSION 3.20)

# CMake initializes Apple deployment defaults during the first project() call.
# Explicit settings and toolchains retain ownership of their target platform.
if (CMAKE_HOST_APPLE AND (NOT CMAKE_SYSTEM_NAME OR CMAKE_SYSTEM_NAME STREQUAL "Darwin")
        AND NOT CMAKE_TOOLCHAIN_FILE AND "$ENV{CMAKE_TOOLCHAIN_FILE}" STREQUAL ""
        AND NOT DEFINED CMAKE_OSX_DEPLOYMENT_TARGET AND "$ENV{MACOSX_DEPLOYMENT_TARGET}" STREQUAL "")
    set(CMAKE_OSX_DEPLOYMENT_TARGET "12.0" CACHE STRING "Minimum macOS deployment target")
endif ()

project(ink VERSION 0.1.1 LANGUAGES NONE)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(INK_BUILD_TESTS "Build Ink theme and interaction tests" OFF)
if (INK_BUILD_TESTS)
    set(HUXERUI_BUILD_TESTING_LIBRARY ON)
endif ()
include("${CMAKE_CURRENT_SOURCE_DIR}/HuxerUIProject.cmake")

huxerui_add_library(ink
        SOURCES
            src/ink.cpp
            src/brush.cpp
            src/indicators.cpp
            src/icons.cpp
        PUBLIC_INCLUDES
            "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>"
            "$<INSTALL_INTERFACE:include>"
)
huxerui_add_resources(ink ROOT resources NAMESPACE ink)
add_library(Ink::Ink ALIAS ink)

if (HUXERUI_LIBRARY_GRAPH_ONLY)
    return()
endif ()

target_compile_features(ink PUBLIC cxx_std_20)
if (MSVC)
    target_compile_options(ink PRIVATE /W4 /permissive-)
else ()
    target_compile_options(ink PRIVATE -Wall -Wextra -Wpedantic)
endif ()

if (INK_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif ()
