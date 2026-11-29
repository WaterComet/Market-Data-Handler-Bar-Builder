include(FetchContent)
FetchContent_Declare(
    googletest
    URL https://github.com/google/googletest/archive/refs/tags/v1.14.0.tar.gz
)
FetchContent_MakeAvailable(googletest)

add_executable(mdb_tests
    test_parser.cpp
    test_bar_builder.cpp
)
target_link_libraries(mdb_tests PRIVATE mdb_core GTest::gtest_main)

include(GoogleTest)
gtest_discover_tests(mdb_tests)