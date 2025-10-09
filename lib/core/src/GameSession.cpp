#include "../include/GameSession.h"
#include <algorithm>

// ------------------------
// Player Implementation
// ------------------------
Player::Player(std::string n, std::string i)
    : name(std::move(n)), id(std::move(i)) {}

// ------------------------
// GameSession Implementation
// ------------------------

GameSession::GameSession(std::string id, GameSpec s)
    : sessionId(std::move(id)), spec(std::move(s))
{
    std::cout << "GameSession created with ID: " << sessionId << "\n";
}

bool GameSession::assignHost(const Player& p) {
    if (sessionHostId) {
        std::cout << "Session already has a host: " << *sessionHostId << "\n";
        return false;
    }
    sessionHostId = p.id;
    std::cout << "Assigned " << p.name << " as session host.\n";
    return true;
}

bool GameSession::addPlayer(const Player& p) {
    if ((int)players.size() >= spec.maxPlayers) {
        std::cout << "Cannot add player " << p.name << ". Session is full.\n";
        return false;
    }
    players.push_back(p);
    std::cout << "Player " << p.name << " added to session.\n";
    return true;
}

bool GameSession::removePlayer(std::string_view name) {
    auto oldSize = players.size();
    std::erase_if(players, [&](const Player& pl){ return pl.name == name; });
    if (players.size() < oldSize) {
        std::cout << "Removed player: " << name << "\n";
        return true;
    }
    std::cout << "Player " << name << " not found in session.\n";
    return false;
}

bool GameSession::startSession() {
    if (state == GameState::RUNNING) {
        std::cout << "Session already running.\n";
        return false;
    }
    if (!sessionHostId) {
        std::cout << "Cannot start session. No host assigned.\n";
        return false;
    }
    state = GameState::RUNNING;
    std::cout << "Session " << sessionId << " has started.\n";
    return true;
}

bool GameSession::endSession() {
    if (state == GameState::ENDED) {
        std::cout << "Session already ended.\n";
        return false;
    }
    state = GameState::ENDED;
    std::cout << "Session " << sessionId << " has ended.\n";
    return true;
}

std::string_view GameSession::getInviteCode() const noexcept {
    return inviteCode;
}

void GameSession::handleCommand(std::string_view cmd) {
    if (cmd.starts_with("/join ")) {
        auto code = cmd.substr(6);
        if (code == inviteCode) {
            std::cout << "Player has joined the server with invite code: " << code << "\n";
        } else {
            std::cout << "Invalid invite code.\n";
        }
    } else if (cmd == "/get inviteCode") {
        std::cout << "Invite Code: " << getInviteCode() << "\n";
    } else {
        std::cout << "Unknown command.\n";
    }
}