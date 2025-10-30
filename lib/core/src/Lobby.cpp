#include "Lobby.h"
#include <random>
#include <sstream>
#include <algorithm>
#include <optional>
#include <cctype>
#include <iostream>
#include "TimeStamp.h"

using networking::Connection;
using networking::Message;

std::string Lobby::trimWhitespace(std::string s) {
    auto not_space = [](unsigned char ch){ return !std::isspace(ch); };
    s.erase(s.begin(), std::find_if(s.begin(), s.end(), not_space));
    s.erase(std::find_if(s.rbegin(), s.rend(), not_space).base(), s.end());
    return s;
}

// ============================================================================
//  Name Validation Helpers
// ============================================================================
bool Lobby::isNameValid(const std::string& name) const {
    // Reject empty names
    if (name.empty()) return false;
    return std::all_of(name.begin(), name.end(),
        [](unsigned char c) { return std::isalnum(c); });
}
bool Lobby::isNameTaken(const std::string& name) const {
    auto toLower = [](const std::string& s) {
        std::string lower = s;
        std::transform(lower.begin(), lower.end(), lower.begin(),
            [](unsigned char c) { return std::tolower(c); });
        return lower;
    };
    const std::string nameLower = toLower(name);
    for (const auto& [_, user] : namedUsers_) {
        if (toLower(user.getName()) == nameLower) {
            return true;
        }
    }
    return false;
}

std::string
 Lobby::getOnlineUsersList() const {
    std::string s = "[LOBBY] Online: ";
    bool first = true;
    for (const auto& [_, user] : namedUsers_) {
        if (!first) s += ", ";
        s += user.getName() + " [" + user.getDisplayRoomID() + "]";
        first = false;
    }
    if (first) s += "(none)";
    return s;
}
// ============================================================================
//  These will be migrated to IOManager to handle
// ============================================================================
void
 Lobby::addPendingMessage(Connection c, const std::string& text) {
    Message m;
    m.connection = c;
    m.text = text;
    pending_.push_back(std::move(m));
}

void
Lobby::broadcastMessage(const std::string& text) {
    for (const auto& kv : namedUsers_) {
        // If a user is in a game room and has mute enabled, lobby messages will not be sent to them (commands remain functional).
        if (gsm_.isInSession(kv.first) && gsm_.isLobbyMuted(kv.first)) {
            continue;
        }
        addPendingMessage(kv.first, text);
    }
}

// ============================================================================
//  Much of this logic will be migrated to IOManager
//	It will continue to handle User state (disconnect / connect, adding to User list)
// ============================================================================
// Used in chatserver.cpp onConnect
void
Lobby::onConnect(Connection c) {
    // connect GameSessionManager to namedUsers_
    //gsm_.setNamedUsers(&namedUsers_);
    // Registers a callback function for the GameSessionManager,
    // allowing it to retrieve the current user's username
    // (also used to display usernames when users enter or leave a room)
    gsm_.addPendingMessage = [this](Connection cc, const std::string& t){ this->addPendingMessage(cc, t); };
    gsm_.broadcastToLobby   = [this](const std::string& t){ this->broadcastMessage(t); };
    gsm_.getUserName = [this](Connection cc) -> std::optional<std::string> {
    if (auto it = namedUsers_.find(cc); it != namedUsers_.end())
        return std::optional<std::string>(it->second.getName());
    return std::nullopt;
    };

    unnamedConnections_.insert(c);
    addPendingMessage(c, "[LOBBY] Welcome!\nPlease enter your username:");
    addPendingMessage(c, getOnlineUsersList());
}

// Used in chatserver.cpp onDisconnect
void
Lobby::onDisconnect(Connection c) {
    gsm_.addPendingMessage = [this](Connection cc, const std::string& t){ this->addPendingMessage(cc, t); };
    gsm_.broadcastToLobby   = [this](const std::string& t){ this->broadcastMessage(t); };
    gsm_.getUserName = [this](Connection cc) -> std::optional<std::string> {
    if (auto it = namedUsers_.find(cc); it != namedUsers_.end())
        return std::optional<std::string>(it->second.getName());
    return std::nullopt;
    };

    // When a user disconnects directly, closeSessionIfOwner() is executed once to close the session,
    // regardless of whether the user is actually a game session owner.
    // This technically triggers an error message "[ERROR] Only Owner can close the current session" if user is not owning any session,
    // but since the user has already disconnected, they will not receive it.
    // The purpose is to ensure, in a simple way, that any session owned by a disconnected user is properly closed and destroyed.
    gsm_.closeSessionIfOwner(c);
    // Similarly, when a user disconnects, they automatically leave the session.
    gsm_.leaveSession(c);

    if (unnamedConnections_.erase(c) > 0) { return; }
    auto it = namedUsers_.find(c);
    if (it == namedUsers_.end()) return;
    const std::string name = it->second.getName();
    namedUsers_.erase(it);

    broadcastMessage("[LOBBY] " + name + " left the lobby.");
    broadcastMessage(getOnlineUsersList());
}

// ============================================================================
//  This will be migrated to IOManager to handle the if/else command search
//	It will not route to GameEngineManager if not handled in Lobby
//	IOManager will handle the dispatching of commands to appropriate object
//		or output text if chat
// ============================================================================
// Used in chatserver.cpp processMessages 
bool
Lobby::onMessage(Connection c, const std::string& text) {
    gsm_.addPendingMessage = [this](Connection cc, const std::string& t){ this->addPendingMessage(cc, t); };
    gsm_.broadcastToLobby   = [this](const std::string& t){ this->broadcastMessage(t); };
    gsm_.getUserName = [this](Connection cc) -> std::optional<std::string> {
    if (auto it = namedUsers_.find(cc); it != namedUsers_.end())
        return std::optional<std::string>(it->second.getName());
    return std::nullopt;
    };

    if (unnamedConnections_.count(c)) {
        std::string candidate = trimWhitespace(text);

        if (!isNameValid(candidate)) {
            addPendingMessage(c, "[LOBBY] Invalid username. Only letters and numbers (A–Z, 0–9) are allowed.");
            return true;
        }
        if (isNameTaken(candidate)) {
            addPendingMessage(c, "[LOBBY] Sorry, that name is taken. Please choose another:");
            return true;
        }

        User u(c, candidate, UserRole::Player);
        namedUsers_.emplace(c, std::move(u));

        // User Integration (tga)
        //namedUsers_.emplace(c, User(c, candidate));

        unnamedConnections_.erase(c);

        TIMESTAMP_OUT("[LOBBY] connection:" << c.id  // Server side output
          << " | Set Username:" << candidate); // Server side output

        addPendingMessage(c, "[LOBBY] Your username is set to: " + candidate);
        addPendingMessage(c, "[LOBBY] Input /help for Command Information ");
        broadcastMessage("[LOBBY] " + candidate + " joined the lobby.");

        // After a new user joins, automatically broadcast the list of currently online users.
        broadcastMessage(getOnlineUsersList());
        return true;
    }

    if (!unnamedConnections_.count(c)) {
        if (gsm_.isCreating(c)) { // If the user is currently creating a game room
            gsm_.continueCreateFlow(c, text);
            return true;
        }

        if (!text.empty() && text[0] == '/') {
            // Try to handle lobby-specific commands first
            if (handleLocalCommand(c, text)) {
                return true;
            }
            // Otherwise, forward to GameSessionManager
            gsm_.handleCommand(c, text);
            return true;
        }

        // modified above to include handleLocalCommand helper
        //if (!text.empty() && text[0] == '/') { // If the input starts with '/', it is treated as a command
        //    gsm_.handleCommand(c, text);
        //    return true;
        //}

        // Otherwise, the user's input is treated as a normal chat message.
        // Depending on whether the user is currently in a room (isInSession),
        // the broadcast message prefix will be either ROOM or LOBBY.
        auto itName = namedUsers_.find(c);
        if (itName != namedUsers_.end()) {
            const std::string name = itName->second.getName();

            const bool inRoom = gsm_.isInSession(c);
            const std::string code = inRoom ? gsm_.sessionOf(c) : std::string{};

            // If you want to use the User object, make sure that in GameEngineManager,
            // the user's roomID is properly updated after /join, /create, /leave, and /close.
            // Currently, I'm using my previous fix — relying on isInSession for checking,
            // since it already includes those state updates.

            if (inRoom) {
                if (auto adapter = gsm_.getAdapterForSession(code)) {
                    adapter->recordInput(name, text);
                }
                const std::string line = "[ROOM " + code + "] " + name + ": " + text;
                gsm_.sendToSession(code, line);
            } else {
                const std::string line = "[LOBBY] " + name + ": " + text;
                broadcastMessage(line);
            }
            return true;
        }
        if (inRoom) {
            if (auto adapter = gsm_.getAdapterForSession(code)) {
                adapter->recordInput(name, text);
            }
            const std::string line = "[ROOM " + code + "] " + name + ": " + text;
            gsm_.sendToSession(code, line);
        } else {
            const std::string line = "[LOBBY] " + name + ": " + text;
            broadcastMessage(line);
        }
        return true;
    }
    return false;
}


std::optional<std::string>
Lobby::getName(networking::Connection c) const {
    if (auto it = namedUsers_.find(c); it != namedUsers_.end()) return it->second.getName();
    return std::nullopt;
}

// In chatserver.cpp processMessages, if user input returns false (If the input is not any command), treat them as regular chat messages instead.
void
Lobby::chat(networking::Connection c, const std::string& text) {
    auto it = namedUsers_.find(c);
    if (it == namedUsers_.end()) return;

    User& user = it->second;
    const std::string& roomID = user.getRoomID();

    // If the user is in a room, send to that session.
    if (gem_->isInSession(c)) {
        const std::string code = gem_->sessionOf(c);
        const std::string line = "[ROOM " + code + "] " + user.getName() + ": " + text;

        // Send to everyone in the session
        gem_->sendToSession(code, line);

        // Echo back to the sender (important!)
        addPendingMessage(c, line);
    }
    else {
        // Otherwise, user is in the lobby → single broadcast
        const std::string line = "[LOBBY] " + user.getName() + ": " + text;
        broadcastMessage(line);
    }
}

std::vector<std::string>
Lobby::listActiveSessionCodes() const {
    return gsm_.listActiveSessionsCodes();
}

std::vector<std::string>
Lobby::listActivePublicSessionCodes() const {
    return gsm_.listActivePublicSessionCodes();
}

// Pending messages to server.send in chatserver.cpp
void
Lobby::exportPendingMessages(std::deque<Message>& outbox) {
    while (!pending_.empty()) {
        outbox.push_back(std::move(pending_.front()));
        pending_.pop_front();
    }
}

bool
Lobby::handleLocalCommand(Connection c, const std::string& text) {
    std::istringstream iss(text);
    std::string cmd;
    iss >> cmd;

    // normalizes command to lower case so if users type `/Create` or `/CreAte` it will still work

    std::transform(cmd.begin(), cmd.end(), cmd.begin(),
        [](unsigned char c) {return std::tolower(c); });

    std::string arg;
    std::getline(iss, arg);
    arg = trimWhitespace(arg);

    if (cmd == "/help") {
        addPendingMessage(c,
    "───────────────[ HELP ]───────────────\n"
    "  /name            - Change your user name\n"
    "  /create          - Create a new game )\n"
    "  /list            - List all public game session rooms\n"
    "  /join            - Join an existing session room by invite code\n"
    "  /leave           - Leave current game session room\n"
    "  /help            - Show help message\n"
    "──────────────────────────────────────");
        return true;
    }

    else if (cmd == "/name") {
        if (arg.empty()) {
            addPendingMessage(c, "[LOBBY] Usage: /name <username>");
            return true;
        }
        if (!isNameValid(arg)) {
            addPendingMessage(c, "[LOBBY] Invalid username. Only letters and numbers (A–Z, 0–9) are allowed.");
            return true;
        }
        if (isNameTaken(arg)) {
            addPendingMessage(c, "[LOBBY] Sorry, that name is taken. Please choose another:");
            return true;
        }

        auto it = namedUsers_.find(c);
        if (it != namedUsers_.end()) {
            it->second.setName(arg);
        } else {
            User u(c, arg, UserRole::Player);
            namedUsers_.emplace(c, std::move(u));
            unnamedConnections_.erase(c);
            broadcastMessage("[LOBBY] " + arg + " joined the lobby.");
         }

        addPendingMessage(c, "[LOBBY] Your username is set to: " + arg);
        broadcastMessage(getOnlineUsersList());
        return true;
    }

    return false; // Not handled here
}


// ============================================================================
//  These will be fully implemented next week
//	IOManager will receive inputs from User, delegate them to appropriate object
//		`/help` will call Lobby::executeCmdHelp() which uses IOManager to output the help list
//		'/create' will call GameEngineManager::executeCmdCreate() which progresses through creating a Game Session
// ============================================================================
/*
// -----------------------------------------------------------------------------
// /help
// -----------------------------------------------------------------------------
void Lobby::executeCmdHelp(IOManager& io, networking::Connection c, const std::string&) {
    io.queueMessage(c, IOManager::Channel::Lobby,
        "───────────────[ HELP ]───────────────\n"
        "  /name <username>  - Change your user name\n"
        "  /create           - Create a new game\n"
        "  /list             - List sessions\n"
        "  /join <code>      - Join existing session\n"
        "  /leave            - Leave current session\n"
        "  /help             - Show this message\n"
        "──────────────────────────────────────");
}

// -----------------------------------------------------------------------------
// /name
// -----------------------------------------------------------------------------
void Lobby::executeCmdName(IOManager& io, networking::Connection c, const std::string& args) {
    std::string name = trimWhitespace(args);
    if (name.empty()) {
        io.queueMessage(c, IOManager::Channel::Lobby, "Usage: /name <username>");
        return;
    }

    if (!isNameValid(name)) {
        io.queueMessage(c, IOManager::Channel::Lobby, "Invalid username. Only letters and numbers (A–Z, 0–9) are allowed.");
        return;
    }
    if (isNameTaken(name)) {
        io.queueMessage(c, IOManager::Channel::Lobby, "That name is taken. Please choose another.");
        return;
    }

    auto it = namedUsers_.find(c);
    if (it != namedUsers_.end()) {
        it->second.setName(name);
    } else {
        User u(c, name, UserRole::Player);
        namedUsers_.emplace(c, std::move(u));
        unnamedConnections_.erase(c);
        broadcastMessage("[LOBBY] " + name + " joined the lobby.");
    }

    io.queueMessage(c, IOManager::Channel::Lobby, "Your username is set to: " + name);
    broadcastMessage(getOnlineUsersList());
}

// -----------------------------------------------------------------------------
// /list
// -----------------------------------------------------------------------------
void Lobby::executeCmdList(IOManager& io, networking::Connection c, const std::string&) {
    io.queueMessage(c, IOManager::Channel::Lobby, "Listing all active public game sessions...");
    // TODO: forward to GameEngineManager when implemented
}
*/