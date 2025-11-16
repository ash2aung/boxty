enable_testing()

add_executable(AllTests
    TestTreeInterpreter.cpp
    ListOpsTest.cpp
    ListAttributesTest.cpp
    TestUser.cpp
    TimerTest.cpp
    ${CMAKE_SOURCE_DIR}/lib/core/src/ListOps.cpp
    # MessageToGroup.cpp
    ${CMAKE_SOURCE_DIR}/lib/core/src/GameEngine.cpp
    TestUser.cpp
    ${CMAKE_SOURCE_DIR}/lib/adapters/src/TreeInterpreter.cpp
    ${CMAKE_SOURCE_DIR}/lib/core/src/User.cpp
    TestLobby.cpp
    ${CMAKE_SOURCE_DIR}/lib/core/src/Lobby.cpp
    ${CMAKE_SOURCE_DIR}/lib/core/src/Timer.cpp
    TestLobby.cpp
    ${CMAKE_SOURCE_DIR}/lib/core/src/Lobby.cpp
    ${CMAKE_SOURCE_DIR}/lib/core/src/Timer.cpp
    ControlStructuresTest.cpp
    ${CMAKE_SOURCE_DIR}/lib/core/src/GameState.cpp
    GameStateTest.cpp
    GameStateIntegrationTest.cpp 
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


# Allows Lobby.h to call private as public during testing (tga)
target_compile_definitions(AllTests PRIVATE UNIT_TEST)

include(GoogleTest)
gtest_discover_tests(AllTests)