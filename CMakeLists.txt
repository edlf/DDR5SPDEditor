cmake_minimum_required(VERSION 3.5)

project(DDR5SPDEditor VERSION 1.0 LANGUAGES CXX)

set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
# Generated ui_*.h files include custom widget headers such as timingedit.h.
set(CMAKE_INCLUDE_CURRENT_DIR ON)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(QT NAMES Qt6 REQUIRED COMPONENTS Widgets)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Core Widgets)

set(Qt6_USE_STATIC_LIBS ON)
set(Qt6_USE_STATIC_RUNTIME ON)

# SPD/XMP/EXPO model code, shared by the app and the unit tests
add_library(ddr5spd_core STATIC
        ddr5spd.h ddr5spd.cpp
        ddr5spd_structs.h
        utilities.h utilities.cpp
        xmp3.h xmp3.cpp
        expo.h expo.cpp
)
target_include_directories(ddr5spd_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(ddr5spd_core PUBLIC Qt${QT_VERSION_MAJOR}::Core)

set(PROJECT_SOURCES
        main.cpp
        mainwindow.cpp
        mainwindow.h
        mainwindow.ui
        xmpprofilewidget.ui
        expoprofilewidget.ui
        moduledetailswidget.ui
)

if(${QT_VERSION_MAJOR} GREATER_EQUAL 6)
    qt_add_executable(DDR5SPDEditor
        MANUAL_FINALIZATION
        ${PROJECT_SOURCES}
        mainwindow_jedec.cpp
        mainwindow_xmp.cpp
        mainwindow_expo.cpp
        profiletab.h
        timingedit.h
        timingedit.cpp
        caslatencyedit.h
        caslatencyedit.cpp
        mainwindow_module.cpp
    )
else()
    add_executable(DDR5SPDEditor
        ${PROJECT_SOURCES}
    )
endif()

target_link_libraries(DDR5SPDEditor PRIVATE ddr5spd_core Qt${QT_VERSION_MAJOR}::Widgets)

set_target_properties(DDR5SPDEditor PROPERTIES
    ${BUNDLE_ID_OPTION}
    MACOSX_BUNDLE_BUNDLE_VERSION ${PROJECT_VERSION}
    MACOSX_BUNDLE_SHORT_VERSION_STRING ${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}
    MACOSX_BUNDLE TRUE
    WIN32_EXECUTABLE TRUE
)

include(GNUInstallDirs)
install(TARGETS DDR5SPDEditor
    BUNDLE DESTINATION .
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

if(QT_VERSION_MAJOR EQUAL 6)
    qt_finalize_executable(DDR5SPDEditor)
endif()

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
