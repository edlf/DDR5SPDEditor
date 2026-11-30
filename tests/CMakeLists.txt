add_executable(ddr5spd_tests
        le16_test.cpp
        profile_files_and_crc_test.cpp
        spd_load_test.cpp
        spd_spec_fields_test.cpp
        spd_struct_test.cpp
        speedbins_test.cpp
        expo_header_test.cpp
        timingticks_test.cpp
        utilities_test.cpp
        xmp_expo_shared_bytes_test.cpp
)
target_link_libraries(ddr5spd_tests PRIVATE ddr5spd GTest::gtest_main)
# Tests read the sample dumps in "SPD examples/".
target_compile_definitions(ddr5spd_tests PRIVATE "SPD_EXAMPLES_DIR=\"${PROJECT_SOURCE_DIR}/SPD examples\"")

include(GoogleTest)
gtest_discover_tests(ddr5spd_tests)
