#include <gtest/gtest.h>

#include "Lobby.h"
#include "User.h"
#include "Server.h"
#include "GameEngineManager.h"
#include <deque>

// ------------------------------------------------------------
// Set up for Lobby Testing
// ------------------------------------------------------------
static networking::Connection makeConn(int id) {
    networking::Connection c;
    c.id = id;
    return c;
}

class LobbyTest : public ::testing::Test {
protected:
    std::unique_ptr<GameEngineManager> gem;
    std::unique_ptr<Lobby> lobby;

    void SetUp() override {
        gem = std::make_unique<GameEngineManager>();
        lobby = std::make_unique<Lobby>();
        lobby->setGameEngineManager(gem.get());
    }

    void flushMessages(std::deque<networking::Message>& out) {
        lobby->exportPendingMessages(out);
    }
};


// ------------------------------------------------------------
// TEST 1 — OnConnect sends welcome + username prompt
    // This just checks that when a user connects, they get the welcome message and username prompt
// ------------------------------------------------------------

TEST_F(LobbyTest, ConnectSendsWelcomeAndNamePrompt) {
    networking::Connection c = makeConn(1);
    lobby->onConnect(c);
    std::deque<networking::Message> out;
    flushMessages(out);
    ASSERT_EQ(out.size(), 2);
    EXPECT_EQ(out[0].connection, c);
    EXPECT_NE(out[0].text.find("Welcome"), std::string::npos);
    EXPECT_EQ(out[1].connection, c);
    EXPECT_NE(out[1].text.find("Please enter your username"), std::string::npos);
}

// ------------------------------------------------------------
// TEST 2 — Invalid username produces an error message
    // Ensures users can't use invalid usernames and are informed when they try / it fails
// ------------------------------------------------------------
TEST_F(LobbyTest, InvalidNameRejected) {
    networking::Connection c = makeConn(2);
    // Connect user
    lobby->onConnect(c);
    // Now send invalid name
    lobby->onMessage(c, "/name !!bad user name is bad!!");
    std::deque<networking::Message> out;
    flushMessages(out);
    EXPECT_EQ(out.size(), 3);
    EXPECT_NE(out[2].text.find("Please enter your username first"), std::string::npos)
        << "Message received: " << out[2].text;
}
// ------------------------------------------------------------
// TEST 3 — Valid username registers and broadcasts join
    // Ensures users can register and see the online list
// ------------------------------------------------------------
TEST_F(LobbyTest, ValidNameRegistersAndBroadcastsJoin) {
    networking::Connection c = makeConn(3);
    // Step 1: user connects
    lobby->onConnect(c);
    // Step 2: user sends valid username ***WITHOUT leading slash***
    lobby->onMessage(c, "Alice");
    // Step 3: collect ALL output
    std::deque<networking::Message> out;
    flushMessages(out);
    ASSERT_GE(out.size(), 4);
    bool foundJoin = false;
    bool foundOnline = false;
    for (auto& m : out) {
        if (m.text.find("joined the lobby") != std::string::npos && m.text.find("Alice") != std::string::npos)
            foundJoin = true;
        if (m.text.find("Online:") != std::string::npos && m.text.find("Alice") != std::string::npos)
           foundOnline = true;
    }
    EXPECT_TRUE(foundJoin) << "Did not see join broadcast message.";
    EXPECT_TRUE(foundOnline) << "Did not see online user list.";
}

// ------------------------------------------------------------
// TEST 4 — After registration, text is treated as lobby chat
    // Ensures users can send chat messages after registration
// ------------------------------------------------------------
TEST_F(LobbyTest, UserChatAfterRegistration) {
    networking::Connection c = makeConn(4);
    // Step 1: user connects
    lobby->onConnect(c);
    // Step 2: user registers "Alice"
    lobby->onMessage(c, "Alice");
    // Step 3: user sends message "Bob"
    lobby->onMessage(c, "Bob");
    // Step 4: collect ALL messages
    std::deque<networking::Message> out;
    flushMessages(out);
    ASSERT_EQ(out.size(), 5);
    bool foundChat = false;
    for (auto& m : out) {
        if (m.text.find("[LOBBY] Alice: Bob") != std::string::npos) {
            foundChat = true;
            break;
        }
    }
    EXPECT_TRUE(foundChat)
        << "Expected lobby chat message '[LOBBY] Alice: Bob' not found.";
}


// TODO Wishlist of Tests to write for Lobby if time


// ------------------------------------------------------------
// TEST 5 — Bare text while unregistered triggers naming flow
// ------------------------------------------------------------

// ------------------------------------------------------------
// TEST 6 — /name with no args enters renaming mode
// ------------------------------------------------------------

// ------------------------------------------------------------
// TEST 7 — Renaming flow (/name then new name) updates username
// ------------------------------------------------------------

// ------------------------------------------------------------
// TEST 8 — Duplicate username is rejected
// ------------------------------------------------------------

// ------------------------------------------------------------
// TEST 9 — /who lists all current registered users
// ------------------------------------------------------------

// ------------------------------------------------------------
// TEST 10 — Lobby chat formats and broadcasts messages correctly
// ------------------------------------------------------------

// ------------------------------------------------------------
// TEST 11 — Unregistered users cannot send lobby chat
// ------------------------------------------------------------

// ------------------------------------------------------------
// TEST 12 — Renaming user causes broadcast of updated /who list
// ------------------------------------------------------------

// ------------------------------------------------------------
// TEST 13 — Disconnect removes user and broadcasts leave message
// ------------------------------------------------------------

// ------------------------------------------------------------
// TEST 14 — Disconnect of unregistered user does NOT broadcast
// ------------------------------------------------------------

// ------------------------------------------------------------
// TEST 15 — onMessage routes to CommandRouter when named & command present
// ------------------------------------------------------------

// ------------------------------------------------------------
// TEST 16 — getUser() returns nullptr for unregistered user
// ------------------------------------------------------------

// ------------------------------------------------------------
// TEST 17 — getUser() returns User* after name registration
// ------------------------------------------------------------
