#include "TreeInterpreter.h"
#include <gtest/gtest.h>

//////////////////////////
// Unit tests for GameSession
//////////////////////////

TEST(TreeInterpretTest, Constructor){
    TreeInterpreter interpreter("SocialGaming.txt");
    EXPECT_TRUE
}
TEST(GameSessionTest, AssignHost) {
    GameSpec spec;
    GameSession session("s1", spec);
    Player alice("Alice", "id1");

    EXPECT_TRUE(session.assignHost(alice));
    EXPECT_EQ(session.getHostId(), "id1");

    Player bob("Bob", "id2");
    EXPECT_FALSE(session.assignHost(bob)); // host already assigned
}

TEST(GameSessionTest, AddPlayer) {
    GameSpec spec;
    GameSession session("s2", spec);
    Player alice("Alice", "id1");
    Player bob("Bob", "id2");

    EXPECT_TRUE(session.addPlayer(alice));
    EXPECT_TRUE(session.addPlayer(bob));
    EXPECT_EQ(session.getPlayers().size(), 2);
}

TEST(GameSessionTest, RemovePlayer) {
    GameSpec spec;
    GameSession session("s3", spec);
    Player alice("Alice", "id1");
    session.addPlayer(alice);

    EXPECT_TRUE(session.removePlayer("Alice"));
    EXPECT_FALSE(session.removePlayer("Bob")); // not present
}

TEST(GameSessionTest, StartEndSession) {
    GameSpec spec;
    GameSession session("s4", spec);
    Player alice("Alice", "id1");

    EXPECT_FALSE(session.startSession()); // no host
    session.assignHost(alice);

    EXPECT_TRUE(session.startSession());
    EXPECT_EQ(session.getState(), GameState::RUNNING);

    EXPECT_TRUE(session.endSession());
    EXPECT_EQ(session.getState(), GameState::ENDED);

    EXPECT_FALSE(session.endSession()); // already ended
}