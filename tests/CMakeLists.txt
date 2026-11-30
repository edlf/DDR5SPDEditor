add_executable(ddr5spd_tests
        utilities_test.cpp
)
target_link_libraries(ddr5spd_tests PRIVATE ddr5spd_core GTest::gtest_main)

include(GoogleTest)
gtest_discover_tests(ddr5spd_tests)
