include(FetchContent)
include(GoogleTest)

set(INSTALL_GTEST OFF)
FetchContent_Declare(
    googletest
    URL https://github.com/google/googletest/archive/refs/tags/v1.15.2.tar.gz
    FIND_PACKAGE_ARGS NAMES GTest
)
FetchContent_MakeAvailable(googletest)

add_executable(dtmf-tests tests.cpp)
target_link_libraries(dtmf-tests PRIVATE dtmf GTest::gtest_main)
target_compile_options(dtmf-tests PRIVATE ${DTMF_WARNINGS})
gtest_discover_tests(dtmf-tests)
