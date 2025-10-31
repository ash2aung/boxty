#include "IOManager.h"
#include "TimeStamp.h"

#include <iostream>

// IOManager is the message router
// 1. Input arrives via chatserver.cpp
// 2. onMessage() determines who needs to handle it
// 3. CommandRouter will handle '/command' and looks up appropriate ICommand
// 4. Command executes via its execute method
// 5. Outgoing messages are collected and pushed to pending_

// Works similar to Lobby previously, but centralizes it and
    // bypasses Lobby having to handle all incoming and outgoing messages

// TODO: Before deployment, remove Channel::Debug


using networking::Connection;
using networking::Message;

// -----------------------------------------------------------------------------
// Constructor
// -----------------------------------------------------------------------------

#include "IOManager.h"
#include "Commands.h"

IOManager::IOManager()
    : lobby_(),
      gem_(),
      router_()
{
    RegisterAllCommands(router_);
    std::cout << "[IOManager] Initialized.\n";
}





// -----------------------------------------------------------------------------
// Prefix helper
// -----------------------------------------------------------------------------
std::string IOManager::prefix(Channel channel) const {
    switch (channel) {
        case Channel::Server:  return "[SERVER] ";             // Connect / disconnect; Initial name pick; Online / Offline
        case Channel::Lobby:   return "[LOBBY] ";              // Commands like help or name changes
        case Channel::Session: return "[SESSION] ";            // Room? Session? Do we need Room ID within this?
        case Channel::Game:    return "[GAME] ";               // Game outputs - "Choose your weapon!"
        case Channel::Debug:   return "[DEBUG] ";              // Can be used to output debug strings for testing
        default:               return "[UNKNOWN] ";            // Other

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
