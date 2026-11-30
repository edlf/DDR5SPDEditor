cmake_minimum_required(VERSION 3.16)

project(DDR5SPDEditor VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(QT NAMES Qt6 REQUIRED COMPONENTS Widgets)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Core Widgets)

set(Qt6_USE_STATIC_LIBS ON)
set(Qt6_USE_STATIC_RUNTIME ON)

# spd/   DDR5 SPD library: SPD/XMP/EXPO structs, accessors and conversions.
#        Needs only QtCore.
# gui/   The editor application (Qt Widgets).
# tests/ Unit tests for the library.
add_subdirectory(spd)
add_subdirectory(gui)

# Unit tests (GoogleTest). Built when GoogleTest is installed, e.g. the
# libgtest-dev package on Debian/Ubuntu; otherwise skipped so the app still
# builds. Turn off with -DDDR5SPDEDITOR_BUILD_TESTS=OFF.
option(DDR5SPDEDITOR_BUILD_TESTS "Build the unit tests (requires GoogleTest)" ON)
if(DDR5SPDEDITOR_BUILD_TESTS)
    find_package(GTest CONFIG QUIET)
    if(GTest_FOUND)
        enable_testing()
        add_subdirectory(tests)
    else()
        message(STATUS "GoogleTest not found: unit tests will not be built")
    endif()
endif()
