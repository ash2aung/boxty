#include "gtest/gtest.h"
#include "FakedScoresRule.h"

TEST(RuleScoresTest, BasicScoreboard)
{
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
    EXPECT_EQ(out.publicLines[1], "Alice: wins=3 ");
    EXPECT_EQ(out.publicLines[2], "Bob: wins=1 ");
    EXPECT_EQ(out.publicLines[3], "Charlie: wins=0 ");
    EXPECT_EQ(out.publicLines[4], "===================");
}
