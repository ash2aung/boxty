#include "Executor.h"
#include <iostream>
#include <algorithm>

Executor::Executor(const GameSpecification& spec)
    : spec(spec) {}

void Executor::onConnect(networking::Connection c) {
    activePlayers_.insert(c);
    addPendingMessage(c, "Welcome! Waiting for other players...");
}

void Executor::onDisconnect(networking::Connection c) {
    activePlayers_.erase(c);
    playerChoices_.erase(c);
    broadcastMessage("A player has disconnected.");
}

bool Executor::onMessage(networking::Connection c, const std::string& text) {
    // Player makes a weapon choice
    if (spec.weapons.find(text) != spec.weapons.end()) {
        playerChoices_[c] = text;
        addPendingMessage(c, "You chose: " + text);
        return true;
    }
    addPendingMessage(c, "Invalid choice. Try again.");
    return false;
}

void Executor::exportPendingMessages(std::deque<networking::Message>& outbox) {
    std::move(pending_.begin(), pending_.end(), std::back_inserter(outbox));
    pending_.clear();
}

void Executor::addPendingMessage(networking::Connection c, const std::string& text) {
    pending_.push_back({c, text});
}

void Executor::broadcastMessage(const std::string& text) {
    for (auto& player : activePlayers_) {
        addPendingMessage(player, text);
    }
}

// Game Logic
void Executor::startGame() {
    std::cout << "[Executor] Starting game: " << spec.name << std::endl;
    broadcastMessage("Game started: " + spec.name);
}

void Executor::executeRound() {
    broadcastMessage("New round! Make your move.");
}

void Executor::decideWinner() {
    // Call rule functions defined in Eshan’s GameSpecification
    auto beatsIt = spec.rules.find("beats");
    if (beatsIt != spec.rules.end())
        beatsIt->second(state);

    auto checkWinnerIt = spec.rules.find("check_winner");
    if (checkWinnerIt != spec.rules.end())
        checkWinnerIt->second(state);

    if (!state.winner.empty())
        broadcastMessage("Winner: " + state.winner);
    else
        broadcastMessage("It’s a tie!");
}

void Executor::run() {
    startGame();
    for (int round = spec.rounds_range.first; round <= spec.rounds_range.second; ++round) {
        executeRound();
    }
    decideWinner();
}