enable_testing()

add_executable(Tests
    TestTreeInterpreter.cpp
    ${CMAKE_SOURCE_DIR}/lib/adapters/TreeInterpreter.cpp
)

target_link_libraries(Tests PRIVATE GTest::gtest_main)

include(GoogleTest)
gtest_discover_tests(Tests)
