#include "IOManager.h"
#include "TimeStamp.h"

#include <iostream>

// IOManager is the message router
// 1. Input arrives via chatserver.cpp
// 2. onMessage() determines who needs to handle it
// 3. CommandRouter will handle '/command' and looks up appropriate ICommand
// 4. Command executes via its execute method
// 5. Outgoing messages are collected and pushed to pending_


using networking::Connection;
using networking::Message;

// -----------------------------------------------------------------------------
// Constructor
// -----------------------------------------------------------------------------

IOManager::IOManager() {
    std::cout << "[IOManager] Initialized\n";

    // Placeholder
    gem_.addPendingMessage = [this](Connection c, const std::string& text) {
        this->addPendingMessage(c, "[From GEM] " + text);
    };
    gem_.broadcastToLobby = [this](const std::string& text) {
        this->broadcast(Channel::Lobby, "[From GEM Broadcast] " + text);
    };
    gem_.getUserName = [this](Connection) -> std::optional<std::string> {
        return std::optional<std::string>("PlaceholderUser");
    };

    // IOCommandHandler registration
    // Lobby
    router_.registerCommand(std::make_unique<CmdHelp>());
    router_.registerCommand(std::make_unique<CmdJoin>());
    router_.registerCommand(std::make_unique<CmdList>());

    // Server
    router_.registerCommand(std::make_unique<CmdCreate>());

    // Session

    // Game
    std::cout << "[IOManager] CommandRouter initialized with "
                  << "core commands registered." << std::endl;
}




// -----------------------------------------------------------------------------
// Prefix helper
// -----------------------------------------------------------------------------
std::string IOManager::prefix(Channel channel) const {
    switch (channel) {
        case Channel::Server:  return "[SERVER] ";
        case Channel::Lobby:   return "[LOBBY] ";
        case Channel::Session: return "[SESSION] ";
        case Channel::Game:    return "[GAME] ";
        default:               return "[UNKNOWN] ";
    }
}

// -----------------------------------------------------------------------------
// Connection Lifecycle
// -----------------------------------------------------------------------------
void IOManager::onConnect(Connection c) {
    std::cout << "[IOManager] onConnect: " << c.id << "\n";
    // Placeholder: delegate to lobby later
}

void IOManager::onDisconnect(Connection c) {
    std::cout << "[IOManager] onDisconnect: " << c.id << "\n";
    // Placeholder: delegate to lobby later
}

// -----------------------------------------------------------------------------
// Message Handling
// -----------------------------------------------------------------------------
// When any message is recieved, this is called and delegates the incoming message based on parameters
void IOManager::onMessage(Connection c, const std::string& text) {
    std::cout << "[IOManager] Message from (" << c.id << "): " << text << "\n";

    if (router_.dispatch(*this, c, text)) {
        // the message was handled by a registered /command
        return;
    }

    // Placeholder
    // TODO Implement correct chat routing
    //lobby_->send(prefix(Lobby), c, text);
}

// -----------------------------------------------------------------------------
// Core Outbound Queue
// -----------------------------------------------------------------------------
void IOManager::addPendingMessage(Connection c, const std::string& text) {
    Message m;
    m.connection = c;
    m.text = text;
    pending_.push_back(std::move(m));
    std::cout << "[IOManager] Queued message for " << c.id << ": " << text << "\n";
}

// Loop to read in anything the User may input into the chat box
void IOManager::exportPendingMessages(std::deque<Message>& out) {
    while (!pending_.empty()) {
        out.push_back(std::move(pending_.front()));
        pending_.pop_front();
    }
}

// -----------------------------------------------------------------------------
// Unified Messaging
// -----------------------------------------------------------------------------
void IOManager::send(Channel channel, Connection c, const std::string& text) {
    addPendingMessage(c, prefix(channel) + text);
}

void IOManager::broadcast(Channel channel, const std::string& text) {
    std::cout << "[IOManager] Broadcast (" << (int)channel << "): " << text << "\n";
    // Placeholder: real implementation would iterate over users
}

void IOManager::sendGroup(Channel channel, const std::vector<Connection>& group, const std::string& text) {
    for (auto& c : group) {
        addPendingMessage(c, prefix(channel) + text);
    }
    std::cout << "[IOManager] Sent group message to " << group.size() << " users.\n";
}

// -----------------------------------------------------------------------------
// Utility
// -----------------------------------------------------------------------------
void IOManager::queueMessage(Connection c, Channel channel, const std::string& text) {
    addPendingMessage(c, prefix(channel) + text);
}
