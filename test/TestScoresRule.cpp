#include "gtest/gtest.h"
#include "FakedScoresRule.h"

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
    ASSERT_EQ(out.publicLines.size(), 5);
    EXPECT_EQ(out.publicLines[0], "=== SCOREBOARD ===");
    EXPECT_EQ(out.publicLines[1], "Alice: wins = 3 ");
    EXPECT_EQ(out.publicLines[2], "Bob: wins = 1 ");
    EXPECT_EQ(out.publicLines[3], "Charlie: wins = 0 ");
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
    ASSERT_EQ(out.publicLines.size(), 5);
    EXPECT_EQ(out.publicLines[0], "=== SCOREBOARD ===");
    EXPECT_EQ(out.publicLines[1], "Alice: wins = 3 choice = Rock ");
    EXPECT_EQ(out.publicLines[2], "Bob: wins = 1 choice = Paper ");
    EXPECT_EQ(out.publicLines[3], "Charlie: wins = 0 choice = Scissors ");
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
    ASSERT_EQ(out.publicLines.size(), 4);
    EXPECT_EQ(out.publicLines[0], "=== SCOREBOARD ===");
    EXPECT_EQ(out.publicLines[1], "Alice: wins = 5 health = <missing> ");
    EXPECT_EQ(out.publicLines[2], "Bob: wins = 2 health = <missing> ");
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
    ASSERT_EQ(out.publicLines.size(), 4);
    EXPECT_EQ(out.publicLines[0], "=== SCOREBOARD ===");
    EXPECT_EQ(out.publicLines[1], "Alice: ");
    EXPECT_EQ(out.publicLines[2], "Bob: ");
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
    ASSERT_EQ(out.publicLines.size(), 4);
    EXPECT_EQ(out.publicLines[0], "=== SCOREBOARD ===");
    EXPECT_EQ(out.publicLines[1], "Alice: wins = 5 health = 95 ");
    EXPECT_EQ(out.publicLines[2], "Bob: wins = 2 health = 100 ");
    EXPECT_EQ(out.publicLines[3], "===================");
}

// 7. Mixed Data Types
// If attributes contain numbers, strings, etc., ensure they stringify consistently (future real-state test).


// 8. Case Sensitivity
// Verify that attribute lookup is case-insensitive.


// 9. Excessive Number of Keys
// Stress test: ensure formatting holds even when many attributes are printed.


// 10. Whitespace Handling
// Ensure no trailing/leading unwanted whitespace beyond the specified behavior.


// 11. Empty Attribute Value
// If an attribute exists but is an empty string, make sure it prints as key="".


// 12. Consistency With Real GameOutput Structures
// Once integrated, ensure real GameOutput matches the fake implementation.


// 13. Integration Score Test (post-integration)
// After implementing RuleExecuter, verify ScoreRule works inside the real interpreter pipeline.
