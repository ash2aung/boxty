#include <gtest/gtest.h>
#include "GameEngine.h"


// Created to allow for testing
// tga, October 20th
class StubSession : public ISessionAdapter {
public:
    bool start() override { return true; }
    void stop() override {}
    std::vector<std::string> players() const override { return {}; }
    void messageAll(const std::string&) override {} // do nothing
    void messageTo(const std::string&, const std::string&) override {}
    void requestInput(const InputRequest&) override {}
    std::optional<std::string> readLatestInput(const std::string&) override { return std::nullopt; }
};

class MessageToGroupTest : public ::testing::Test {
protected:
    std::shared_ptr<StubSession> stubSession = std::make_shared<StubSession>();
    GameEngine engine{stubSession};

    void SetUp() override {
        EngineStateSnapshot state = {};
        state.players = {"Alice", "Bob", "Charlie", "Diana"};
        state.playersGroup.emplace(networking::Connection{1}, Player{"", "Alice", PlayerState1{}});
        state.playersGroup.emplace(networking::Connection{2}, Player{"", "Bob", PlayerState1{}});
        state.playersGroup.emplace(networking::Connection{3}, Player{"", "Charlie", PlayerState1{}});
        state.playersGroup.emplace(networking::Connection{4}, Player{"", "Diana", PlayerState1{}});
        engine.updateState(state);

    }

    void TearDown() override {

    }
};

// Change players //
TEST_F(MessageToGroupTest, UpdatePlayerList) {
    EXPECT_EQ(engine.state().players.size(), 4);
    EXPECT_EQ(engine.state().playersGroup.size(), 4);
    EngineStateSnapshot newState = {};
    newState.players = {"Eve", "Frank"};
    newState.playersGroup.emplace(networking::Connection{5}, Player{"group1", "Eve", PlayerState1{}});
    newState.playersGroup.emplace(networking::Connection{6}, Player{"group2", "Frank", PlayerState1{}});
    engine.updateState(newState);

    EXPECT_EQ(engine.state().playersGroup.size(), 2);
    EXPECT_EQ(engine.state().players[0], "Eve");
    EXPECT_EQ(engine.state().players[1], "Frank");
}

// Message to all //
TEST_F(MessageToGroupTest, MessageAll) {
    engine.messageAllTest("Hello, players!");
    EngineStateSnapshot newState = {};
    newState.playersGroup.emplace(networking::Connection{1}, Player{"group1", "Eve", PlayerState1{}});
    newState.playersGroup.emplace(networking::Connection{2}, Player{"group2", "Frank", PlayerState1{}});
    newState.players = {"Eve", "Frank"};
    engine.updateState(newState);
    engine.messageAllTest("Welcome, new players!");
}

// Message to groups //
TEST_F(MessageToGroupTest, MessageGroups) {
    EngineStateSnapshot newState = {};
    newState.players = {"Eve", "Frank", "Grace", "Heidi"};
    newState.playersGroup.emplace(networking::Connection{5}, Player{"admins", "Eve", PlayerState1{}});
    newState.playersGroup.emplace(networking::Connection{6}, Player{"admins", "Frank", PlayerState1{}});
    newState.playersGroup.emplace(networking::Connection{7}, Player{"moderators", "Grace", PlayerState1{}});
    newState.playersGroup.emplace(networking::Connection{8}, Player{"moderators", "Heidi", PlayerState1{}});
    engine.concatenateState(newState);
    EXPECT_EQ(engine.state().players.size(), 8);
    EXPECT_EQ(engine.state().playersGroup.size(), 8);

    engine.messageGroupTest("admins", "This is a message to admins.");
    engine.messageAllTest("This is a message to all players.");

    engine.messageGroupTest("moderators", "This is a message to moderators.");
    engine.messageGroupTest("admins", "This is another message to all admin players.");
}

// Message to one person //
TEST_F(MessageToGroupTest, MessageIndividuals) {
    engine.messageTest("Alice", "Hello, Alice!");
    engine.messageTest("Bob", "Hello, Bob!");
    EngineStateSnapshot newState = {};
    newState.playersGroup.emplace(networking::Connection{5}, Player{"admins", "Eve", PlayerState1{}});
    newState.playersGroup.emplace(networking::Connection{6}, Player{"admins", "Frank", PlayerState1{}});
    newState.players = {"Eve", "Frank"};
    engine.state().playersGroup.at(networking::Connection{1}).groupName = "admins";
    engine.concatenateState(newState);

    engine.messageTest("Charlie", "Hello, Charlie!");
    engine.messageGroupTest("admins", "This is a message to all admin players.");
    engine.messageAllTest("This is a message to all players.");
}  