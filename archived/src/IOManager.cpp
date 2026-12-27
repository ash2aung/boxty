#include "IOManager.h"
#include "TimeStamp.h"

#include <iostream>

using networking::Connection;
using networking::Message;

IOManager::IOManager()
    : lobby_(),
      gem_(),
      //router_()
{
    //RegisterAllCommands(router_);
    TIMESTAMP_OUT("IOManager Initialized.");
}


// -----------------------------------------------------------------------------
// Connection Lifecycle
// -----------------------------------------------------------------------------
void IOManager::onConnect(Connection c) {
        TIMESTAMP_OUT("IOManager::onConnect Called.");
}

void IOManager::onDisconnect(Connection c) {
        TIMESTAMP_OUT("IOManager::onDisconnect Called.");
}

// -----------------------------------------------------------------------------
// Message Handling
// -----------------------------------------------------------------------------
// When any message is recieved, this is called and delegates the incoming message based on parameters
void IOManager::onMessage(Connection c, const std::string& text) {
    if (!text.empty() && text[0] == '/') {
        if (lobby_.handleCommand(c, text))
            return;
        if (gem_.handleCommand(c, text))
            return;
        addPendingMessage(c, "[ERROR] Unknown command. Use '/help' to see available commands."
    return;
    }
    // Lobby Chat
    lobby_.onMessage(c, text);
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
