#include "TestServer.h"

TEST(TextClient, PlaysAWholeGame) {
    TestServer server;
    server.joinServer(1, "Olive");
    server.joinServer(2, "Ann");
    server.joinServer(3, "Bob");
    server.joinServer(4, "Cy");

    EXPECT_TRUE(contains(server.say(1, "/create"), "1. Words"));
    EXPECT_TRUE(contains(server.say(1, "9"), "Enter a number from the list"));
    EXPECT_TRUE(contains(server.say(1, "1"), "(1-3)"));
    EXPECT_TRUE(contains(server.say(1, "4"), "out of range"));
    EXPECT_TRUE(contains(server.say(1, "2"), "Rounds (default 1)"));
    EXPECT_TRUE(contains(server.say(1, "2"), "public/private"));
    EXPECT_TRUE(contains(server.say(1, "public"), "The invite code is"));
    const std::string code = server.gem.sessionOf(server.connection(1))->code();
    EXPECT_TRUE(contains(server.say(2, "/list"), code + ": Words (players 0/2, audience 0)"));

    // The owner is not a player
    EXPECT_TRUE(contains(server.say(1, "/start"), "at least 1"));
    EXPECT_TRUE(contains(server.say(2, "/join " + code), "1 = player, 2 = audience"));
    EXPECT_TRUE(contains(server.say(2, "1"), "Joined " + code + " as player"));
    server.say(3, "/join " + code);
    server.say(3, "1");
    EXPECT_TRUE(contains(server.say(4, "/join " + code), "full. Joining as audience instead"));
    EXPECT_TRUE(contains(server.say(2, "/start"), "Only the owner"));

    server.read(2); server.read(4);
    EXPECT_TRUE(contains(server.say(1, "/start"), "Round 1"));
    EXPECT_TRUE(contains(server.read(4), "Round 1")); // the audience sees the main screen
    std::string ann = server.read(2);
    EXPECT_TRUE(contains(ann, "A word? (100 seconds)"));
    EXPECT_FALSE(contains(ann, "Round 1"));           // players only see their phone

    EXPECT_TRUE(contains(server.say(1, "/hello"), "no question for you"));
    EXPECT_TRUE(contains(server.say(2, "/answer Hello There"), "Your answer is in"));
    server.say(3, "/bye");
    EXPECT_TRUE(contains(server.read(1), "Words: Hello There, bye"));
    server.say(2, "/x");
    server.say(3, "/y");
    const std::string screen = server.read(1);
    EXPECT_TRUE(contains(screen, "Scores (score)"));
    EXPECT_TRUE(contains(screen, "The game is over."));

    // Playing again with the same people
    EXPECT_TRUE(contains(server.say(1, "/start"), "Round 1"));
    EXPECT_TRUE(contains(server.say(1, "/restart"), "(yes/no)"));
    EXPECT_TRUE(contains(server.say(1, "yes"), "has been reset"));
    EXPECT_TRUE(contains(server.say(2, "/x"), "not started yet"));
}

TEST(TextClient, OwnerCanJoinTheirOwnGame) {
    TestServer server;
    server.joinServer(1, "Olive");
    const std::string code = server.createSession(1);
    server.say(1, "/join " + code);
    EXPECT_TRUE(contains(server.say(1, "1"), "as player"));
    EXPECT_TRUE(contains(server.say(1, "/join " + code), "already"));
    const std::string all = server.say(1, "/start");
    EXPECT_TRUE(contains(all, "Round 1"));
    EXPECT_TRUE(contains(all, "A word?"));
}

TEST(TextClient, LeavingAndClosing) {
    TestServer server;
    server.joinServer(1, "Olive");
    server.joinServer(2, "Ann");
    const std::string code = server.createSession(1);
    server.say(2, "/join " + code);
    server.say(2, "1");
    server.say(1, "/start");
    EXPECT_TRUE(contains(server.say(2, "/leave"), "back in the lobby"));
    EXPECT_TRUE(contains(server.read(1), "not enough players left"));
    EXPECT_EQ(server.gem.findSession(code)->state(), GameSession::State::Waiting);

    server.say(2, "/join " + code);
    server.say(2, "1");
    EXPECT_TRUE(contains(server.say(2, "/close"), "Only the owner"));
    server.read(2);
    server.disconnect(1); // a text client can't come back, so its session ends
    EXPECT_TRUE(contains(server.read(2), "Olive closed the session"));
    EXPECT_EQ(server.gem.findSession(code), nullptr);
    EXPECT_FALSE(server.gem.isInSession(server.connection(2)));
}

TEST(TextClient, SwitchingSessionsAsksFirst) {
    TestServer server;
    server.joinServer(1, "Olive");
    server.joinServer(2, "Oscar");
    server.joinServer(3, "Ann");
    const std::string first = server.createSession(1), second = server.createSession(2);
    server.say(3, "/join " + first);
    server.say(3, "1");
    EXPECT_TRUE(contains(server.say(3, "/join " + second), "(yes/no)"));
    EXPECT_TRUE(contains(server.say(3, "hm"), "yes or no"));
    EXPECT_TRUE(contains(server.say(3, "yes"), "1 = player"));
    EXPECT_TRUE(contains(server.say(3, "1"), "Joined " + second));
    EXPECT_EQ(server.gem.findSession(first)->count(SeatRole::Player), 0);
}

TEST(TextClient, ChatAndPrivacy) {
    TestServer server;
    server.joinServer(1, "Olive");
    server.joinServer(2, "Ann");
    const std::string code = server.createSession(1);
    EXPECT_TRUE(contains(server.say(2, "/list"), "(none)"));
    EXPECT_FALSE(contains(server.say(2, "/who"), code)); // a private code stays private
    EXPECT_TRUE(contains(server.say(1, "hello"), "[ROOM " + code + "] Olive: hello"));
    EXPECT_EQ(server.read(2), "");
    EXPECT_TRUE(contains(server.say(1, "/name Other"), "can't change your name"));
    EXPECT_TRUE(contains(server.say(2, "/nonsense"), "Unknown command"));
    EXPECT_TRUE(contains(server.say(2, "/join ZZZZZZ"), "no session with that code"));
}

TEST(TextClient, PlayersCannotJoinHalfway) {
    TestServer server;
    server.joinServer(1, "Olive");
    server.joinServer(2, "Ann");
    server.joinServer(3, "Bob");
    const std::string code = server.createSession(1);
    server.say(2, "/join " + code);
    server.say(2, "1");
    server.say(1, "/start");
    EXPECT_TRUE(contains(server.say(3, "/join " + code), "already started"));
    EXPECT_EQ(server.gem.findSession(code)->count(SeatRole::Audience), 1);
}
