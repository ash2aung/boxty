#include "NetworkSessionAdapter.h"
#include <iostream>


// The NetworkSessionAdapter acts as a bridge between GameEngine and the Lobby/GameSessionManager.
// It doesn’t directly talk to sockets — instead, it uses the same function callbacks (from Lobby)
// that GameSessionManager already depends on (addPendingMessage, broadcastToLobby, getUserName).
// // TODO: Refactor to use composition instead of inheritance
// I did this because ISessionAdapter is a pure interface only virtual methods
NetworkSessionAdapter::NetworkSessionAdapter(
    std::function<void(networking::Connection, const std::string&)> addMessageFn,
    std::function<void(const std::string&)> broadcastFn,
    std::function<std::optional<std::string>(networking::Connection)> getNameFn,
    std::unordered_map<networking::Connection, User, networking::ConnectionHash>* namedUsers
)
    : addPendingMessage_(std::move(addMessageFn)),
      broadcastToLobby_(std::move(broadcastFn)),
      getUserName_(std::move(getNameFn)),
      namedUsers_(namedUsers)
{}

bool NetworkSessionAdapter::start() {
    // TODO: Extend start() to initialize game session networking and player state
    if (!namedUsers_) {
        std::cerr << "[ERROR] NetworkSessionAdapter::start() failed — namedUsers_ not set.\n";
        return false;
    }
    std::cout << "[Adapter] Game session started.\n";
    return true;
}

void NetworkSessionAdapter::stop() {
    // TODO: Expand stop() to fully terminate active game sessions.
    if (broadcastToLobby_) {
        broadcastToLobby_("[SYSTEM] Session stopped.");
    }
    if (namedUsers_) {
        namedUsers_->clear();
    }
    std::cout << "[DEBUG] NetworkSessionAdapter stopped.\n";
    std::cout << "[Adapter] Game session stopped.\n";
}

std::vector<std::string> NetworkSessionAdapter::players() const {
    std::vector<std::string> result;
    for (const auto& [_, user] : *namedUsers_) {
        result.push_back(user.getName()); 
    }
    return result;
}


void NetworkSessionAdapter::messageAll(const std::string& text) {
    if (!namedUsers_ || !addPendingMessage_) return;
    for (const auto& [conn, _] : *namedUsers_)
        addPendingMessage_(conn, text);
}

void NetworkSessionAdapter::messageTo(const std::string& target, const std::string& text) {
    for (const auto& [conn, user] : *namedUsers_) {
        if (user.getName() == target) { 
            addPendingMessage_(conn, text);
        }
    }
}

void NetworkSessionAdapter::requestInput(const InputRequest& req) {
    if (!namedUsers_ || !addPendingMessage_) return;

    std::string prompt = "[REQUEST] " + req.prompt;
    if (!req.choices.empty()) {
        prompt += " (Choices: ";
        for (auto& c : req.choices) prompt += c + " ";
        prompt += ")";
    }

     for (const auto& [conn, user] : *namedUsers_) {
        if (user.getName() == req.target) { 
            addPendingMessage_(conn, prompt);
            break;
        }
    }
}

std::optional<std::string> NetworkSessionAdapter::readLatestInput(const std::string& player) {
    auto it = latestInputs_.find(player);
    if (it != latestInputs_.end()) return it->second;
    return std::nullopt;
}

void NetworkSessionAdapter::recordInput(const std::string& player, const std::string& text) {
    latestInputs_[player] = text;
}