enable_testing()


add_executable(AllTests
    ListOpsTest.cpp
    ${CMAKE_SOURCE_DIR}/lib/core/src/ListOps.cpp
)
add_executable(TestTreeInterpreter
    TestTreeInterpreter.cpp
    ${CMAKE_SOURCE_DIR}/lib/adapters/src/TreeInterpreter.cpp
)

target_link_libraries(
        TestTreeInterpreter
    PRIVATE 
        adapters
)

target_link_libraries(
        AllTests 
    PRIVATE 
        GTest::gtest_main
)

target_include_directories(TestTreeInterpreter
    PRIVATE
        ${CMAKE_SOURCE_DIR}/lib/core/include
        ${CMAKE_SOURCE_DIR}/lib/adapters/include
)

target_include_directories(AllTests
    PRIVATE
        ${CMAKE_SOURCE_DIR}/lib/core/include
        ${CMAKE_SOURCE_DIR}/lib/adapters/include
)

include(GoogleTest)
gtest_discover_tests(AllTests)
