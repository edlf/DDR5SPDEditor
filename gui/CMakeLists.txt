# The editor application.
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
# Generated ui_*.h files include custom widget headers such as timingedit.h.
set(CMAKE_INCLUDE_CURRENT_DIR ON)

qt_add_executable(DDR5SPDEditor
    MANUAL_FINALIZATION
    main.cpp
    mainwindow.h mainwindow.cpp
    mainwindow_jedec.cpp
    mainwindow_xmp.cpp
    mainwindow_expo.cpp
    mainwindow_module.cpp
    mainwindow_speedbins.cpp
    errorlogtab.h errorlogtab.cpp
    formhelpers.h formhelpers.cpp
    hexviewtab.h hexviewtab.cpp
    organizationtab.h organizationtab.cpp
    refreshmanagementgroup.h refreshmanagementgroup.cpp
    registeredannexgroup.h registeredannexgroup.cpp
    sdrampackageform.h sdrampackageform.cpp
    supportdevicesgroup.h supportdevicesgroup.cpp
    profiletab.h
    timingedit.h timingedit.cpp
    caslatencyedit.h caslatencyedit.cpp
    mainwindow.ui
    xmpprofilewidget.ui
    expoprofilewidget.ui
    moduledetailswidget.ui
    organizationtab.ui
)

target_link_libraries(DDR5SPDEditor PRIVATE ddr5spd Qt${QT_VERSION_MAJOR}::Widgets)

set_target_properties(DDR5SPDEditor PROPERTIES
    ${BUNDLE_ID_OPTION}
    MACOSX_BUNDLE_BUNDLE_VERSION ${PROJECT_VERSION}
    MACOSX_BUNDLE_SHORT_VERSION_STRING ${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}
    MACOSX_BUNDLE TRUE
    WIN32_EXECUTABLE TRUE
    # Keep the binary at the top of the build directory (build/DDR5SPDEditor),
    # where the release workflow packages it from.
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}
)

include(GNUInstallDirs)
install(TARGETS DDR5SPDEditor
    BUNDLE DESTINATION .
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

qt_finalize_executable(DDR5SPDEditor)
