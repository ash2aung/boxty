# GameSession static library
add_library(GameSession STATIC
    lib/src/GameSession.cpp
)
target_include_directories(GameSession PUBLIC lib/include)

# GameSession demo executable
add_executable(GameSessionDemo
    lib/src/GameSession.cpp
    GameSessionDemo.cpp
)
target_include_directories(GameSessionDemo PRIVATE lib/include)
target_link_libraries(GameSessionDemo PRIVATE GameSession)

# GameSession unit tests
add_executable(GameSessionTest
    test/GameSessionTest.cpp
)
target_include_directories(GameSessionTest PRIVATE lib/include)
target_link_libraries(GameSessionTest PRIVATE GameSession GTest::gtest_main)

include(GoogleTest)
gtest_discover_tests(GameSessionTest)
