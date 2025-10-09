#pragma once

#include "Server.h"
#include "ServerAdministrator.h"   // Eshan’s structs
#include <unordered_map>
#include <unordered_set>
#include <deque>
#include <string>
#include <optional>
#include <functional>

class Executor {
public:
    explicit Executor(const GameSpecification& spec);

    // Same interface as Lobby
    void onConnect(networking::Connection c);
    void onDisconnect(networking::Connection c);
    bool onMessage(networking::Connection c, const std::string& text);
    void exportPendingMessages(std::deque<networking::Message>& outbox);

    // Game-specific
    void startGame();
    void executeRound();
    void decideWinner();
    void run();

private:
    void addPendingMessage(networking::Connection c, const std::string& text);
    void broadcastMessage(const std::string& text);

    // Players
    std::unordered_set<networking::Connection, networking::ConnectionHash> activePlayers_;
    std::unordered_map<networking::Connection, std::string, networking::ConnectionHash> playerChoices_;

    // Outgoing messages
    std::deque<networking::Message> pending_;

    // Game state
    GameSpecification spec;
    GameState state;
};