add_executable(AllTests
    ExpressionEvalTest.cpp
    ExpressionParserTest.cpp
    FuzzRegressionTest.cpp
    GameCatalogTest.cpp
    GameEngineTest.cpp
    GameEngineManagerTest.cpp
    GameStateTest.cpp
    JsonSpecificationTest.cpp
    ListAttributesTest.cpp
    ListOpsTest.cpp
    ListRulesTest.cpp
    TestLobby.cpp
    TestTreeInterpreter.cpp
    WebCommandsTest.cpp
)

target_link_libraries(AllTests PRIVATE
    GTest::gtest_main
    core
    adapters
)

# The tests read their own games from test/specs, and check every game that comes with the server
target_compile_definitions(AllTests PRIVATE
    TEST_SPECS="${CMAKE_CURRENT_SOURCE_DIR}/specs"
    SHIPPED_SPECS="${PROJECT_SOURCE_DIR}/resources/specs"
)

include(GoogleTest)
gtest_discover_tests(AllTests)
