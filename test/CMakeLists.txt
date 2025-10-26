enable_testing()

add_executable(AllTests
    TestTreeInterpreter.cpp
    ListOpsTest.cpp
    TestUser.cpp
    GameSessionStateTest.cpp
    TimerTest.cpp
    ${CMAKE_SOURCE_DIR}/lib/core/src/ListOps.cpp
    # MessageToGroup.cpp
    ${CMAKE_SOURCE_DIR}/lib/core/src/GameEngine.cpp
    TestUser.cpp
    ${CMAKE_SOURCE_DIR}/lib/adapters/src/TreeInterpreter.cpp
    ${CMAKE_SOURCE_DIR}/lib/core/src/User.cpp
<<<<<<< HEAD
<<<<<<< HEAD
    GameEngineTest.cpp
=======
    TestLobby.cpp
    ${CMAKE_SOURCE_DIR}/lib/core/src/Lobby.cpp
    ${CMAKE_SOURCE_DIR}/lib/core/src/Timer.cpp
>>>>>>> origin/Iteration-2(SPR2)
=======
    GameEngineTest.cpp
    TestLobby.cpp
    ${CMAKE_SOURCE_DIR}/lib/core/src/Lobby.cpp
    ${CMAKE_SOURCE_DIR}/lib/core/src/Timer.cpp
>>>>>>> c365b6d39599f1b6bd1a0d25c32f188430a643a4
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


# Allows Lobby.h to call private as public during testing (tga)
target_compile_definitions(AllTests PRIVATE UNIT_TEST)

include(GoogleTest)
gtest_discover_tests(AllTests)