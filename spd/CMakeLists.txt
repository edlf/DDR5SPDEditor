# DDR5 SPD library: the JEDEC SPD layout (ddr5spd_structs.h), the DDR5SPD,
# XMP 3.0 and EXPO classes that read and edit it, and timing/CRC/voltage
# conversions. It has no GUI code and only needs QtCore (for QByteArray).
add_library(ddr5spd STATIC
        ddr5spd.h ddr5spd.cpp
        ddr5spd_structs.h
        expo.h expo.cpp
        utilities.h utilities.cpp
        xmp3.h xmp3.cpp
)
target_include_directories(ddr5spd PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(ddr5spd PUBLIC Qt${QT_VERSION_MAJOR}::Core)
