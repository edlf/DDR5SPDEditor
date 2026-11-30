# DDR5 SPD library: the JEDEC SPD layout (ddr5spd_structs.h), the DDR5SPD,
# XMP 3.0 and EXPO classes that read and edit it, timing/CRC/voltage
# conversions, and the JEDEC speed bin tables. It has no GUI code and only
# needs QtCore (for QByteArray).
add_library(ddr5spd STATIC
        ddr5spd.h ddr5spd.cpp
        ddr5spd_structs.h
        deviceinfo.h deviceinfo.cpp
        bitfield.h
        clockdriver.h clockdriver.cpp
        errorlog.h errorlog.cpp
        expo.h expo.cpp
        profilebytes.h profilebytes.cpp
        registeredannex.h registeredannex.cpp
        sdrampackage.h sdrampackage.cpp
        speedbins.h speedbins.cpp speedbins_data.cpp
        timingticks.h
        utilities.h utilities.cpp
        xmp3.h xmp3.cpp
)
target_include_directories(ddr5spd PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(ddr5spd PUBLIC Qt${QT_VERSION_MAJOR}::Core)
