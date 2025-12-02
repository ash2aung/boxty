enable_testing()

add_executable(AllTests
    TestTreeInterpreter.cpp
    ExpressionEvalTest.cpp
    ListOpsTest.cpp
    ListAttributesTest.cpp
    ListRulesTest.cpp
    TestUser.cpp
    TimerTest.cpp
    GameStateTest.cpp
    #ControlStructuresTest.cpp
    TestLobby.cpp
    TestCommandLeave.cpp
    TestScoresRule.cpp
    FakedScoresRule.cpp
    ${CMAKE_SOURCE_DIR}/lib/core/src/ListOps.cpp
    ${CMAKE_SOURCE_DIR}/lib/core/src/GameEngine.cpp
    ${CMAKE_SOURCE_DIR}/lib/adapters/src/TreeInterpreter.cpp
    ${CMAKE_SOURCE_DIR}/lib/core/src/User.cpp
    ${CMAKE_SOURCE_DIR}/lib/core/src/Lobby.cpp
    ${CMAKE_SOURCE_DIR}/lib/core/src/Timer.cpp
    ${CMAKE_SOURCE_DIR}/lib/core/src/Lobby.cpp
    ${CMAKE_SOURCE_DIR}/lib/core/src/Timer.cpp
    ${CMAKE_SOURCE_DIR}/lib/core/src/GameState.cpp
    ${CMAKE_SOURCE_DIR}/lib/core/src/GameEngineManager.cpp
    ${CMAKE_SOURCE_DIR}/test/FakedScoresRule.cpp
)


target_link_libraries(AllTests PRIVATE 
    GTest::gtest_main
    core
    adapters
    spdlog::spdlog 
    fmt::fmt
)


target_include_directories(AllTests
    PRIVATE
        ${CMAKE_SOURCE_DIR}/lib/core/include
        ${CMAKE_SOURCE_DIR}/lib/adapters/include
        ${CMAKE_SOURCE_DIR}/lib/networking/include
        ${boost_variant_SOURCE_DIR}/include
        ${boost_variant2_SOURCE_DIR}/include
)


target_compile_definitions(AllTests PRIVATE UNIT_TEST)
include(GoogleTest)
gtest_discover_tests(AllTests)
