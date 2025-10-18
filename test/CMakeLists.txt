enable_testing()


add_executable(AllTests
    TestTreeInterpreter.cpp
    ListOpsTest.cpp
    ${CMAKE_SOURCE_DIR}/lib/core/src/ListOps.cpp
    ${CMAKE_SOURCE_DIR}/lib/adapters/src/TreeInterpreter.cpp
)


target_link_libraries(
        AllTests 
    PRIVATE 
        adapters
        GTest::gtest_main
)


target_include_directories(AllTests
    PRIVATE
        ${CMAKE_SOURCE_DIR}/lib/core/include
        ${CMAKE_SOURCE_DIR}/lib/adapters/include
)

include(GoogleTest)
gtest_discover_tests(AllTests)
