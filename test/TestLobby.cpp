#include <gtest/gtest.h>
#include "Lobby.h"
#include "User.h"
#include "Server.h"

// ------------------------------------------------------------
// Command capitalization and name uniqueness tests
// ------------------------------------------------------------
/*
TEST(LobbyCommandTest, AcceptsMixedCaseCommands) {
    Lobby lobby;
    networking::Connection c{1};

    lobby.onConnect(c);
    lobby.onMessage(c, "Alice");

    // All variants of /create should be normalized to lowercase internally
    EXPECT_TRUE(lobby.onMessage(c, "/Create"));
    EXPECT_TRUE(lobby.onMessage(c, "/CrEaTe"));
    EXPECT_TRUE(lobby.onMessage(c, "/CREATE"));
    EXPECT_TRUE(lobby.onMessage(c, "/create"));
}

TEST(LobbyNameTest, RejectsNamesThatDifferOnlyByCase) {
    Lobby lobby;
    networking::Connection c1{1};
    networking::Connection c2{2};

    lobby.onConnect(c1);
    EXPECT_TRUE(lobby.onMessage(c1, "TJ"));

    lobby.onConnect(c2);
    EXPECT_TRUE(lobby.test_isNameTaken("Tj"));
    EXPECT_TRUE(lobby.test_isNameTaken("tj"));
    EXPECT_TRUE(lobby.test_isNameTaken("TJ"));
}

TEST(LobbyNameTest, PreservesCapitalizationWhenAccepted) {
    Lobby lobby;
    networking::Connection c1{1};

    lobby.onConnect(c1);
    lobby.onMessage(c1, "TJ");

    auto name = lobby.getName(c1);
    ASSERT_TRUE(name.has_value());
    EXPECT_EQ(name.value(), "TJ"); // preserves capitalization
}

// ------------------------------------------------------------
// Edge case and behavior tests
// ------------------------------------------------------------

class LobbyEdgeCaseTest : public ::testing::Test {
protected:
    Lobby lobby;
    networking::Connection conn1{1};
    networking::Connection conn2{2};

    void SetUp() override {
        lobby.onConnect(conn1);
        lobby.onConnect(conn2);
    }
};

// Username starting with '/' is rejected (non-alphanumeric)
TEST_F(LobbyEdgeCaseTest, RejectsCommandLikeUsernames) {
    std::string invalidName = "/hi";
    EXPECT_FALSE(lobby.test_isNameValid(invalidName));

    bool handled = lobby.onMessage(conn1, invalidName);
    EXPECT_TRUE(handled); // processed as invalid
}

// Sending "/name" with no argument returns a usage hint
TEST_F(LobbyEdgeCaseTest, NameCommandWithoutArgumentShowsUsage) {
    lobby.onMessage(conn1, "Alice");
    bool handled = lobby.onMessage(conn1, "/name");
    EXPECT_TRUE(handled);
}

// "/name <newname>" changes the username properly
TEST_F(LobbyEdgeCaseTest, NameCommandChangesUserName) {
    lobby.onMessage(conn1, "Bob");
    bool handled = lobby.onMessage(conn1, "/name Charlie");
    EXPECT_TRUE(handled);

    auto name = lobby.getName(conn1);
    ASSERT_TRUE(name.has_value());
    EXPECT_EQ(name.value(), "Charlie");
}

// Name uniqueness check prevents duplicates (case-insensitive)
TEST_F(LobbyEdgeCaseTest, PreventsDuplicateNamesCaseInsensitive) {
    lobby.onMessage(conn1, "Diana");

    // Second user tries to take same name (different case)
    bool handled = lobby.onMessage(conn2, "diana");
    EXPECT_TRUE(handled); // handled as invalid input

    // Second connection should remain unnamed
    auto name2 = lobby.getName(conn2);
    EXPECT_FALSE(name2.has_value());
}

// Sending blank usernames is rejected
TEST_F(LobbyEdgeCaseTest, RejectsEmptyUsername) {
    bool handled = lobby.onMessage(conn1, "   ");
    EXPECT_TRUE(handled);
}

// "/help" works regardless of capitalization
TEST_F(LobbyEdgeCaseTest, HelpCommandAlwaysWorks) {
    lobby.onMessage(conn1, "Ella");
    bool handled = lobby.onMessage(conn1, "/HELP");
    EXPECT_TRUE(handled);
}

// ------------------------------------------------------------
// Additional targeted validation tests
// ------------------------------------------------------------

// Rejects names with invalid characters
TEST_F(LobbyEdgeCaseTest, RejectsInvalidCharactersInName) {
    lobby.onMessage(conn1, "Alex");

    bool handled = lobby.onMessage(conn1, "/name Al!ce");
    EXPECT_TRUE(handled);

    auto name = lobby.getName(conn1);
    ASSERT_TRUE(name.has_value());
    EXPECT_EQ(name.value(), "Alex"); // unchanged
}

// Rejects blank /name argument
TEST_F(LobbyEdgeCaseTest, RejectsBlankNameArgument) {
    lobby.onMessage(conn1, "Bob");

    bool handled = lobby.onMessage(conn1, "/name    ");
    EXPECT_TRUE(handled);

    auto name = lobby.getName(conn1);
    ASSERT_TRUE(name.has_value());
    EXPECT_EQ(name.value(), "Bob"); // unchanged
}
*/
