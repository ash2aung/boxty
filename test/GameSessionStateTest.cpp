#include <gtest/gtest.h>
#include "GameSession.h"
#include "hardcodedRSP_GameState.h"
#include <memory>
#include <string>
#include <variant>
#include <algorithm>

// 1. GameState Creation in GameSession
TEST(GameSessionStateTest, GameStateCreation) {
    GameSession session("test_code", networking::Connection{0});
    
    ASSERT_NO_THROW(session.gameState());
    ASSERT_EQ(session.gameState().name(), "");
    ASSERT_EQ(session.gameState().playerCount(), 0);
    ASSERT_EQ(session.gameState().currentRound(), 0);
}

// 2. GameState Player Management - Test synchronization
TEST(GameSessionStateTest, PlayerSynchronization) {
    GameSession session("test_code", networking::Connection{0});
    game::GameState& state = session.gameState();
    
    networking::Connection player1{1};
    session.addPlayer(player1);
    state.initializePlayer("player1");
    
    ASSERT_EQ(state.playerCount(), 1);
    ASSERT_EQ(state.players()[0], "player1");
    
    session.remove(player1);
    state.removePlayer("player1");
    
    ASSERT_EQ(state.playerCount(), 0);
}

TEST(GameSessionStateTest, MultiplePlayerManagement) {
    GameSession session("test_code", networking::Connection{0});
    game::GameState& state = session.gameState();
    
    std::vector<networking::Connection> connections;
    std::vector<std::string> playerNames;
    
    for (int i = 1; i <= 5; i++) {
        networking::Connection player{static_cast<unsigned int>(i)};
        std::string playerName = "player" + std::to_string(i);
        session.addPlayer(player);
        state.initializePlayer(playerName);
        
        connections.push_back(player);
        playerNames.push_back(playerName);
    }
    
    ASSERT_EQ(state.playerCount(), 5);
    
    auto returnedPlayers = state.players();
    std::sort(returnedPlayers.begin(), returnedPlayers.end());
    std::sort(playerNames.begin(), playerNames.end());
    ASSERT_EQ(returnedPlayers, playerNames);
    
    for (int i = 4; i >= 0; i--) {
        session.remove(connections[i]);
        state.removePlayer(playerNames[i]);
    }
    
    ASSERT_EQ(state.playerCount(), 0);
}

// 3. Game Rule Enforcement - Using state update method
TEST(GameSessionStateTest, GameRuleEnforcement) {
    GameSession session("rps_game", networking::Connection{0});
    game::GameState& state = session.gameState();
    
    state.setName("Rock Paper Scissors");
    state.setCurrentRound(1);
    state.setTotalRounds(3);
    
    networking::Connection player1{1};
    networking::Connection player2{2};
    session.addPlayer(player1);
    session.addPlayer(player2);
    state.initializePlayer("player1");
    state.initializePlayer("player2");
    
    game::VariableValue p1Choice{std::string("rock")};
    game::VariableValue p2Choice{std::string("scissors")};
    state.setVariable("player1_choice", p1Choice);
    state.setVariable("player2_choice", p2Choice);
    
    // Simple scoring rule implementation
    auto tallyScores = [&state]() {
        auto p1Choice = state.getVariable("player1_choice");
        auto p2Choice = state.getVariable("player2_choice");
        
        if (!p1Choice || !p2Choice) return;
        
        std::string choice1 = std::get<std::string>(p1Choice->data);
        std::string choice2 = std::get<std::string>(p2Choice->data);
        
        int p1Score = 0;
        int p2Score = 0;
        
        auto p1ScoreVar = state.getVariable("player1_score");
        auto p2ScoreVar = state.getVariable("player2_score");
        
        if (p1ScoreVar) p1Score = std::get<int>(p1ScoreVar->data);
        if (p2ScoreVar) p2Score = std::get<int>(p2ScoreVar->data);
        
        if ((choice1 == "rock" && choice2 == "scissors") ||
            (choice1 == "scissors" && choice2 == "paper") ||
            (choice1 == "paper" && choice2 == "rock")) {
            p1Score++;
        }
        else if (choice1 != choice2) {
            p2Score++;
        }
        
        state.setVariable("player1_score", game::VariableValue{p1Score});
        state.setVariable("player2_score", game::VariableValue{p2Score});
    };
    
    tallyScores();
    
    auto p1ScoreVar = state.getVariable("player1_score");
    ASSERT_TRUE(p1ScoreVar.has_value());
    ASSERT_EQ(std::get<int>(p1ScoreVar->data), 1);
    
    auto p2ScoreVar = state.getVariable("player2_score");
    ASSERT_FALSE(p2ScoreVar.has_value() && std::get<int>(p2ScoreVar->data) > 0);
    
    state.setCurrentRound(2);
    state.setVariable("player1_choice", game::VariableValue{std::string("scissors")});
    state.setVariable("player2_choice", game::VariableValue{std::string("rock")});
    tallyScores();
    
    state.setCurrentRound(3);
    state.setVariable("player1_choice", game::VariableValue{std::string("paper")});
    state.setVariable("player2_choice", game::VariableValue{std::string("rock")});
    tallyScores();
    
    p1ScoreVar = state.getVariable("player1_score");
    p2ScoreVar = state.getVariable("player2_score");
    ASSERT_TRUE(p1ScoreVar.has_value());
    ASSERT_TRUE(p2ScoreVar.has_value());
    
    int p1FinalScore = std::get<int>(p1ScoreVar->data);
    int p2FinalScore = std::get<int>(p2ScoreVar->data);
    
    ASSERT_EQ(p1FinalScore, 2);
    ASSERT_EQ(p2FinalScore, 1);
    
    if (p1FinalScore > p2FinalScore) {
        state.setVariable("winner", game::VariableValue{std::string("player1")});
    } else if (p2FinalScore > p1FinalScore) {
        state.setVariable("winner", game::VariableValue{std::string("player2")});
    } else {
        state.setVariable("winner", game::VariableValue{std::string("tie")});
    }
    
    auto winnerVar = state.getVariable("winner");
    ASSERT_TRUE(winnerVar.has_value());
    ASSERT_EQ(std::get<std::string>(winnerVar->data), "player1");
}

/*
// 4. State Change Broadcasting
class MockBroadcastSession : public GameSession {
public:
    MockBroadcastSession(const std::string& inviteCode, networking::Connection host)
        : GameSession(inviteCode, host), broadcastCount(0) {}
    
    void broadcastStateUpdate(const std::string& update) override {
        broadcastMessages.push_back(update);
        broadcastCount++;
    }
    
    int getBroadcastCount() const { return broadcastCount; }
    const std::vector<std::string>& getBroadcastMessages() const { return broadcastMessages; }
    
private:
    int broadcastCount;
    std::vector<std::string> broadcastMessages;
};

TEST(GameSessionStateTest, StateChangeBroadcasting) {
    MockBroadcastSession session("broadcast_test", networking::Connection{0});
    game::GameState& state = session.gameState();
    
    networking::Connection player1{1};
    session.addPlayer(player1);
    state.initializePlayer("player1");
    
    int initialCount = session.getBroadcastCount();
    
    state.setName("Broadcast Test Game");
    session.broadcastGameState();
    
    ASSERT_GT(session.getBroadcastCount(), initialCount);
    
    bool foundGameName = false;
    for (const auto& msg : session.getBroadcastMessages()) {
        if (msg.find("Broadcast Test Game") != std::string::npos) {
            foundGameName = true;
            break;
        }
    }
    ASSERT_TRUE(foundGameName);
}*/