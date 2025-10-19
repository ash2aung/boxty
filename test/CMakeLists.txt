enable_testing()


add_executable(AllTests
    TestTreeInterpreter.cpp
    ListOpsTest.cpp
    TestUser.cpp
    GameSessionStateTest.cpp
    ${CMAKE_SOURCE_DIR}/lib/core/src/ListOps.cpp
    MessageToGroup.cpp
    ${CMAKE_SOURCE_DIR}/lib/core/src/GameEngine.cpp
    TestUser.cpp
    ${CMAKE_SOURCE_DIR}/lib/adapters/src/TreeInterpreter.cpp
    ${CMAKE_SOURCE_DIR}/lib/core/src/User.cpp
)
add_executable(ParseTests
    ParsingTest.cpp
    ${CMAKE_SOURCE_DIR}/lib/adapters/src/TreeInterpreter.cpp
)

target_link_libraries(ParseTests PRIVATE
    adapters
)

target_link_libraries(AllTests PRIVATE 
    GTest::gtest_main
    core
    adapters
)

target_include_directories(AllTests
    PRIVATE
        ${CMAKE_SOURCE_DIR}/lib/core/include
        ${CMAKE_SOURCE_DIR}/lib/adapters/include
        ${CMAKE_SOURCE_DIR}/lib/networking/include
)
target_include_directories(ParseTests
    PRIVATE
        ${CMAKE_SOURCE_DIR}/lib/adapters/include
)

include(GoogleTest)
gtest_discover_tests(AllTests)