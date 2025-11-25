#include "gtest/gtest.h"
#include "FakedScoresRule.h"


/*
Design thoughts:
- For RPS example, there's only scores ["wins"] but more are potentially possible with other .game file types.
- Scores could potentially have multiple keys, e.g., ["wins", "choice"]
- The output will be dependent on the key requested via the .game file
    - If the key is missing, it should print "<missing>"
    - If the key is present but the player does not have that attribute, it should print // TODO: ??
    - If the key is present and the player does have that attribute, it should print the value
    - If the attribute is present but the key for score doesn't include it, it should be skipped
    - If the attribute is present but the key for score includes it but the value is empty, it should print // TODO: ??
*/


// 1. Basic Scoreboard
// Ensures that the scoreboard is printed correctly
TEST(RuleScoresTest, BasicScoreboard) {
    std::vector<FakePlayer> players = {
        { "Alice",   { {"wins","3"}, {"choice","Rock"} } },
        { "Bob",     { {"wins","1"}, {"choice","Paper"} } },
        { "Charlie", { {"wins","0"}, {"choice","Scissors"} } }
    };
    Scores rule = { {"wins"} };
    GameOutput out;
    ExecuteScoreRule(players, rule, out);
    //PrintScoreOutput(out);
    ASSERT_EQ(out.publicLines.size(), 5);
    EXPECT_EQ(out.publicLines[0], "=== SCOREBOARD ===");
    EXPECT_EQ(out.publicLines[1], "Alice        |   wins: 3 ");
    EXPECT_EQ(out.publicLines[2], "Bob          |   wins: 1 ");
    EXPECT_EQ(out.publicLines[3], "Charlie      |   wins: 0 ");
    EXPECT_EQ(out.publicLines[4], "===================");
}

// 2. Multiple Keys
// Verify that multiple attributes are printed in order (e.g., wins + choice).
TEST(RuleScoresTest, MultipleKeys) {
    std::vector<FakePlayer> players = {
        { "Alice",   { {"wins","3"}, {"choice","Rock"}, {"health","42"} } },
        { "Bob",     { {"wins","1"}, {"choice","Paper"} } },
        { "Charlie", { {"wins","0"}, {"choice","Scissors"} } }
    };
    // Request more than one key
    Scores rule = { {"wins", "choice"} };
    GameOutput out;
    ExecuteScoreRule(players, rule, out);
    //PrintScoreOutput(out);
    ASSERT_EQ(out.publicLines.size(), 5);
    EXPECT_EQ(out.publicLines[0], "=== SCOREBOARD ===");
    EXPECT_EQ(out.publicLines[1], "Alice        |   wins: 3    |   choice: Rock ");
    EXPECT_EQ(out.publicLines[2], "Bob          |   wins: 1    |   choice: Paper ");
    EXPECT_EQ(out.publicLines[3], "Charlie      |   wins: 0    |   choice: Scissors ");
    EXPECT_EQ(out.publicLines[4], "===================");
}

// 3. Missing Keys
// If a key does not exist for a player, the output should contain "<missing>".
TEST(RuleScoresTest, MissingKey) {
    std::vector<FakePlayer> players = {
        { "Alice",   { {"wins","5"} } },
        { "Bob",     { {"wins","2"}, {"bonus","999"} } }
    };
    // Request a key that does NOT exist: "health"
    Scores rule = { {"wins", "health"} };
    GameOutput out;
    ExecuteScoreRule(players, rule, out);
    //PrintScoreOutput(out);
    ASSERT_EQ(out.publicLines.size(), 4);
    EXPECT_EQ(out.publicLines[0], "=== SCOREBOARD ===");
    EXPECT_EQ(out.publicLines[1], "Alice        |   wins: 5    |   health: <missing> ");
    EXPECT_EQ(out.publicLines[2], "Bob          |   wins: 2    |   health: <missing> ");
    EXPECT_EQ(out.publicLines[3], "===================");
}

// 4. No Players
// If the players list is empty, the scoreboard should print only the header and footer.
TEST(RuleScoresTest, NoPlayers) {
    // No players at all
    std::vector<FakePlayer> players = { };
    // Any keys are fine — rule should still run
    Scores rule = { {"wins"} };
    GameOutput out;
    ExecuteScoreRule(players, rule, out);
    //PrintScoreOutput(out);
    ASSERT_EQ(out.publicLines.size(), 2);
    EXPECT_EQ(out.publicLines[0], "=== SCOREBOARD ===");
    EXPECT_EQ(out.publicLines[1], "===================");
}

// 5. Empty Keys List
// If the score rule has zero keys, each player line should still appear but contain no attributes.
TEST(RuleScoresTest, EmptyKeysList) {
    std::vector<FakePlayer> players = {
        { "Alice",   { {"wins","3"}, {"choice","Rock"} } },
        { "Bob",     { {"wins","1"}, {"choice","Paper"} } }
    };
    // The rule requests zero keys
    Scores rule = { { } };
    GameOutput out;
    ExecuteScoreRule(players, rule, out);
    //PrintScoreOutput(out);
    ASSERT_EQ(out.publicLines.size(), 4);
    EXPECT_EQ(out.publicLines[0], "=== SCOREBOARD ===");
    EXPECT_EQ(out.publicLines[1], "Alice     ");
    EXPECT_EQ(out.publicLines[2], "Bob       ");
    EXPECT_EQ(out.publicLines[3], "===================");
}

// 6. Players With Extra Attributes / Out Of Order Attributes From Requested
// Ensure that only the requested keys are printed, even if players have many additional attributes.
// Ensure it skips irrelevant attributes in the order requested.
TEST(RuleScoresTest, ExtraAttributes) {
    std::vector<FakePlayer> players = {
        { "Alice",   { {"wins","5"}, {"bonus","42"}, {"health","95"}, {"luck","100"}, {"level","10"} } },
        { "Bob",     { {"wins","2"}, {"bonus","999"}, {"health","100"}, {"luck","1000" } } }
    };
    // Request a key that does NOT exist: "health"
    Scores rule = { {"wins", "health"} };
    GameOutput out;
    ExecuteScoreRule(players, rule, out);
    //PrintScoreOutput(out);
    ASSERT_EQ(out.publicLines.size(), 4);
    EXPECT_EQ(out.publicLines[0], "=== SCOREBOARD ===");
    EXPECT_EQ(out.publicLines[1], "Alice        |   wins: 5    |   health: 95 ");
    EXPECT_EQ(out.publicLines[2], "Bob          |   wins: 2    |   health: 100 ");
    EXPECT_EQ(out.publicLines[3], "===================");
}

// 7. Mixed Data Types
// If attributes contain numbers, strings, etc., ensure they stringify consistently.
TEST(RuleScoresTest, MixedDataTypes) {
    std::vector<FakePlayer> players = {
        { "Alice", {
                {"wins", "3"},          // number stored as string
                {"team", "blue"},       // string
                {"active", "true"}      // boolean-as-string
        }},
        { "Bob", {
                {"wins", "1"},          // number stored as string
                {"team", "red"},        // string
                {"active", "false"}     // boolean-as-string
        }}
    };
    // Request a mix of numerical, textual, and boolean-like values
    Scores rule = { {"wins", "team", "active"} };
    GameOutput out;
    ExecuteScoreRule(players, rule, out);
    //PrintScoreOutput(out);
    ASSERT_EQ(out.publicLines.size(), 4);
    EXPECT_EQ(out.publicLines[0], "=== SCOREBOARD ===");
    EXPECT_EQ(out.publicLines[1], "Alice        |   wins: 3    |   team: blue    |   active: true ");
    EXPECT_EQ(out.publicLines[2], "Bob          |   wins: 1    |   team: red    |   active: false ");
    EXPECT_EQ(out.publicLines[3], "===================");
}

// 8. Case Sensitivity
// Verify that attribute lookup is case-sensitive.
// TODO: Should we allow normalization? I feel like without forces correctness of the .game file (which is good).
TEST(RuleScoresTest, CaseSensitivity) {
    std::vector<FakePlayer> players = {
        { "Alice", { {"wins", "3"} } }
    };
    // Purposely use incorrect capitalization
    Scores rule = { {"Wins"} };
    GameOutput out;
    ExecuteScoreRule(players, rule, out);
    //PrintScoreOutput(out);
    EXPECT_EQ(out.publicLines[1], "Alice        |   Wins: <missing> ");
}

// 9. Large Number of Keys
// Stress test: ensure formatting holds when many attributes are printed.
TEST(RuleScoresTest, LargeNumberOfKeys) {
    std::vector<FakePlayer> players = {
        { "Alice", {
                    {"a1", "V1"}, {"a2",""}, {"a3","V3"}, {"a4","V4"}, {"a5",""},
                    {"a6","V6"}, {"a7","V7"}, {"a8",""}, {"a9","V9"}, {"a10","V10"}
        }},
        { "Bob", {
                    {"a1",""}, {"a3","V3"}, {"a5","V5"}, {"a7",""}, {"a9","V9"}
        }}
    };
    Scores rule = { {"a1","a2","a3","a4","a5","a6","a7","a8","a9","a10"} };
    GameOutput out;
    ExecuteScoreRule(players, rule, out);
    //PrintScoreOutput(out);
    ASSERT_EQ(out.publicLines.size(), 4);
    EXPECT_EQ(out.publicLines[0], "=== SCOREBOARD ===");
    EXPECT_EQ(out.publicLines[1],
        "Alice     "
        "   |   a1: V1 "
        "   |   a2:  "
        "   |   a3: V3 "
        "   |   a4: V4 "
        "   |   a5:  "
        "   |   a6: V6 "
        "   |   a7: V7 "
        "   |   a8:  "
        "   |   a9: V9 "
        "   |   a10: V10 ");
    EXPECT_EQ(out.publicLines[2],
        "Bob       "
        "   |   a1:  "
        "   |   a2: <missing> "
        "   |   a3: V3 "
        "   |   a4: <missing> "
        "   |   a5: V5 "
        "   |   a6: <missing> "
        "   |   a7:  "
        "   |   a8: <missing> "
        "   |   a9: V9 "
        "   |   a10: <missing> ");
    EXPECT_EQ(out.publicLines[3], "===================");
}

// 10. Whitespace Handling
// Ensure no trailing/leading unwanted whitespace beyond the specified behavior.
TEST(RuleScoresTest, WhitespaceHandling) {
    std::vector<FakePlayer> players = {
        { "Alice", { {"wins", "3"}, {"choice", "Rock"} } }
    };
    // Request two keys to check spacing
    Scores rule = { {"wins", "choice"} };
    GameOutput out;
    ExecuteScoreRule(players, rule, out);
    //PrintScoreOutput(out);
    ASSERT_EQ(out.publicLines.size(), 3);
    EXPECT_EQ(out.publicLines[0], "=== SCOREBOARD ===");
    // Exact expected formatting:
    // - No leading whitespace
    // - Keys printed in order
    // - Exactly ONE space after each attribute
    // - No trailing whitespace after the final space
    EXPECT_EQ(out.publicLines[1], "Alice        |   wins: 3    |   choice: Rock ");
    EXPECT_EQ(out.publicLines[2], "===================");
}

// 11. Empty Attribute Value
// If an attribute exists but is an empty string, make sure it prints as key="".
TEST(RuleScoresTest, EmptyAttributeValue) {
    std::vector<FakePlayer> players = {
        { "Alice", { {"wins", ""}, {"choice", "Rock"} } },
        { "Bob",   { {"wins", "2"}, {"choice", ""} } }
    };
    Scores rule = { {"wins", "choice"} };
    GameOutput out;
    ExecuteScoreRule(players, rule, out);
    //PrintScoreOutput(out);
    ASSERT_EQ(out.publicLines.size(), 4);
    EXPECT_EQ(out.publicLines[0], "=== SCOREBOARD ===");
    // Note: empty values should still print key =
    EXPECT_EQ(out.publicLines[1], "Alice        |   wins:     |   choice: Rock ");
    EXPECT_EQ(out.publicLines[2], "Bob          |   wins: 2    |   choice:  ");
    EXPECT_EQ(out.publicLines[3], "===================");
}

// TODO Once real version is implemented
// 12. Consistency With Real GameOutput Structures
// Once ScoreRule is integrated into RuleExecuter and tied to the real GameState,
// ensure that the output formatting produced by RuleExecuter matches the behaviour
// verified in the FakeScoresRule tests:
    // - Header and footer structure
    // - Correct spacing for attributes
    // - Proper ordering of players and keys
    // - "<missing>" behavior for absent attributes
// This test cannot be implemented until RuleExecuter integration is complete.

// TODO Once real version is implemented
// 13. Integration Score Test (post-integration)
// After RuleExecuter is implemented and the Scores AST node is wired into
// the real rule execution pipeline:
    // Create a minimal .game script such as:
    //     rules {
    //         scores ["wins"];
    //     }
// Load it through the real parser to build,
// Run it using the real RuleExecuter and GameState,
// And assert that GameOutput.publicLines exactly matches the expected scoreboard.
// This test verifies integration across:
    // - Parsing
    // - tree construction
    // - RuleExecuter dispatch
    // - GameState value lookup
    // - GameEngine/GameEngineManager execution flow
// This test cannot be implemented until the interpreter integration phase.




