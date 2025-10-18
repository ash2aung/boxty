enable_testing()

add_executable(AllTests
    ListOpsTest.cpp
    GameSessionStateTest.cpp
    ${CMAKE_SOURCE_DIR}/lib/core/src/ListOps.cpp
    MessageToGroup.cpp
    ${CMAKE_SOURCE_DIR}/lib/core/src/GameEngine.cpp
    TestUser.cpp
    ${CMAKE_SOURCE_DIR}/lib/core/src/User.cpp
)

target_link_libraries(AllTests PRIVATE 
    GTest::gtest_main
    core
)

target_include_directories(AllTests
    PRIVATE
        ${CMAKE_SOURCE_DIR}/lib/core/include
        ${CMAKE_SOURCE_DIR}/lib/adapters/include
        ${CMAKE_SOURCE_DIR}/lib/networking/include
)

include(GoogleTest)
gtest_discover_tests(AllTests)