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


// TODO Centralize in IOMANAGER
std::string Lobby::trimWhitespace(std::string s) {
    auto not_space = [](unsigned char ch){ return !std::isspace(ch); };
    s.erase(s.begin(), std::find_if(s.begin(), s.end(), not_space));
    s.erase(std::find_if(s.rbegin(), s.rend(), not_space).base(), s.end());
    return s;
}

// ============================================================================
//  Name Validation Helpers
// ============================================================================
std::optional<std::string>
Lobby::validateNameRequest(const std::string& name) const {
    if (name.empty())
        return "[LOBBY] Usage: /name <username>";
    if (!isNameValid(name))
        return "[LOBBY] Invalid username. Only letters and numbers (A–Z, 0–9) are allowed.";
    if (isNameTaken(name))
        return "[LOBBY] Sorry, that name is taken.";
    return std::nullopt; // success
}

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
    // Reject duplicate names
    const std::string nameLower = toLower(name);
    for (const auto& [_, user] : namedUsers_) {
        if (toLower(user.getName()) == nameLower) {
            return true;
        }
    }
    return false;
}

// ============================================================================
//  User Related
// ============================================================================
std::optional<std::string>
Lobby::getName(networking::Connection c) const {
    if (auto it = namedUsers_.find(c); it != namedUsers_.end()) return it->second.getName();
    return std::nullopt;
}

std::string
 Lobby::getOnlineUsersList() const {
    std::string list = "[LOBBY] Online: ";
    bool first = true;
    for (const auto& [_, user] : namedUsers_) {
        if (!first) list += ", ";
        list += user.getName() + " [" + user.getDisplayRoomID() + "]";
        first = false;
    }
    if (first) list += "(none)";
    return list;
}

bool Lobby::setUserName(networking::Connection c, const std::string& name) {
    auto it = namedUsers_.find(c);
    if (it == namedUsers_.end())
        return false;
    it->second.setName(name);
    return true;
}

void Lobby::addUser(networking::Connection c, const std::string& name) {
    namedUsers_.emplace(c, User(c, name, UserRole::Player)); //TODO User doesn't need to hold role anymore
    unnamedConnections_.erase(c);
}



// ============================================================================
//  TODO GAME ENGINE MANAGER
// ============================================================================
std::vector<std::string>
Lobby::listActiveSessionCodes() const {
    return gem_.listActiveSessionsCodes();
}

std::vector<std::string>
Lobby::listActivePublicSessionCodes() const {
    return gem_.listActivePublicSessionCodes();
}

// TODO IOMANAGER
void
 Lobby::addPendingMessage(Connection c, const std::string& text) {
    Message m;
    m.connection = c;
    m.text = text;
    pending_.push_back(std::move(m));
}

// TODO IOMANAGER
void
Lobby::broadcastMessage(const std::string& text) {
    for (const auto& kv : namedUsers_) {
        // If a user is in a game room and has mute enabled, lobby messages will not be sent to them (commands remain functional).
        if (gem_.isInSession(kv.first) && gem_.isLobbyMuted(kv.first)) {
            continue;
        }
        addPendingMessage(kv.first, text);
    }
}

// TODO IOMANAGER HYBRID
void
Lobby::onConnect(Connection c) {
    // connect GameSessionManager to namedUsers_
    //gem_.setNamedUsers(&namedUsers_);
    // Registers a callback function for the GameSessionManager,
    // allowing it to retrieve the current user's username
    // (also used to display usernames when users enter or leave a room)
    gem_.addPendingMessage = [this](Connection cc, const std::string& t){ this->addPendingMessage(cc, t); };
    gem_.broadcastToLobby   = [this](const std::string& t){ this->broadcastMessage(t); };
    gem_.getUserName = [this](Connection cc) -> std::optional<std::string> {
    if (auto it = namedUsers_.find(cc); it != namedUsers_.end())
        return std::optional<std::string>(it->second.getName());
    return std::nullopt;
    };

    unnamedConnections_.insert(c);
    addPendingMessage(c, "[LOBBY] Welcome!\nPlease enter your username:");
    addPendingMessage(c, getOnlineUsersList());
}

// TODO IOMANAGER HYBRID
void
Lobby::onDisconnect(Connection c) {
    gem_.addPendingMessage = [this](Connection cc, const std::string& t){ this->addPendingMessage(cc, t); };
    gem_.broadcastToLobby   = [this](const std::string& t){ this->broadcastMessage(t); };
    gem_.getUserName = [this](Connection cc) -> std::optional<std::string> {
    if (auto it = namedUsers_.find(cc); it != namedUsers_.end())
        return std::optional<std::string>(it->second.getName());
    return std::nullopt;
    };

    // When a user disconnects directly, closeSessionIfOwner() is executed once to close the session,
    // regardless of whether the user is actually a game session owner.
    // This technically triggers an error message "[ERROR] Only Owner can close the current session" if user is not owning any session,
    // but since the user has already disconnected, they will not receive it.
    // The purpose is to ensure, in a simple way, that any session owned by a disconnected user is properly closed and destroyed.
    gem_.closeSessionIfOwner(c);
    // Similarly, when a user disconnects, they automatically leave the session.
    gem_.leaveSession(c);

    if (unnamedConnections_.erase(c) > 0) { return; }
    if (auto it = namedUsers_.find(c); it != namedUsers_.end()) {
        User& user = it->second;
        namedUsers_.erase(it);
        broadcastMessage("[LOBBY] " + user.getName() + " left the lobby.");
        broadcastMessage(getOnlineUsersList());
    }
}

// TODO IOMANAGER
bool
Lobby::onMessage(Connection c, const std::string& text) {
    gem_.addPendingMessage = [this](Connection cc, const std::string& t){ this->addPendingMessage(cc, t); };
    gem_.broadcastToLobby   = [this](const std::string& t){ this->broadcastMessage(t); };
    gem_.getUserName = [this](Connection cc) -> std::optional<std::string> {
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
        if (gem_.isCreating(c)) { // If the user is currently creating a game room
            gem_.handleCreateFlow(c, text);
            return true;
        }
        if (gem_.isJoining(c)) { // If the user is currently joining a game room
            gem_.handleJoinFlow(c, text);
            return true;
        }

        if (!text.empty() && text[0] == '/') {
            // Try to handle lobby-specific commands first
            if (handleLocalCommand(c, text)) {
                return true;
            }
            // Otherwise, forward to GameSessionManager
            gem_.handleCommand(c, text);
            return true;
        }

        User* user = nullptr;
        auto itName = namedUsers_.find(c);
        if (itName != namedUsers_.end()) {
            user = &itName->second;

            const bool inRoom = gem_.isInSession(c);
            const std::string code = inRoom ? gem_.sessionOf(c) : std::string{};

            if (inRoom) {
                // ─────────────── ROOM CHAT ───────────────
                const std::string line = "[ROOM " + code + "] " + user->getName() + ": " + text;

                // Send to everyone in the same room
                gem_.sendToSession(code, line);


            } else {
                // ─────────────── LOBBY CHAT ───────────────
                const std::string line = "[LOBBY] " + user->getName() + ": " + text;
                broadcastMessage(line);
            }
            return true;
        }
    }
    return false;
}



// TODO
void
Lobby::chat(networking::Connection c, const std::string& text) {
    auto it = namedUsers_.find(c);
    if (it == namedUsers_.end()) return;

    User& user = it->second;
    const std::string& roomID = user.getRoomID();

    // If the user is in a room, send to that session.
    if (gem_.isInSession(c)) {
        const std::string code = gem_.sessionOf(c);
        const std::string line = "[ROOM " + code + "] " + user.getName() + ": " + text;

        // Send to everyone in the session
        gem_.sendToSession(code, line);

        // Echo back to the sender (important!)
        addPendingMessage(c, line);
    }
    else {
        // Otherwise, user is in the lobby → single broadcast
        const std::string line = "[LOBBY] " + user.getName() + ": " + text;
        broadcastMessage(line);
    }
}


// TODO IOMANAGER
void
Lobby::exportPendingMessages(std::deque<Message>& outbox) {
    while (!pending_.empty()) {
        outbox.push_back(std::move(pending_.front()));
        pending_.pop_front();
    }
}

// TODO COMMANDROUTER
bool
Lobby::handleLocalCommand(Connection c, const std::string& text) {
    std::istringstream iss(text);
    std::string cmd;
    iss >> cmd;
    // normalizes command to lower case so if users type `/Create` or `/CreAte` it will still work
    std::transform(cmd.begin(), cmd.end(), cmd.begin(),
        [](unsigned char c) {return std::tolower(c); });
    // Extract arg
    std::string arg;
    std::getline(iss, arg);
    arg = trimWhitespace(arg);
    // Route to dispatcher
    return executeCommand(c, cmd, arg);
}

// TODO COMMANDROUTER
bool
Lobby::executeCommand(networking::Connection c, const std::string& cmd, const std::string& arg) {
    if (cmd == "/help") {
        executeCmdHelp(c);
        return true;
    }
    if (cmd == "/name") {
        executeCmdName(c, arg);
        return true;
    }
    if (cmd == "/who") {
        executeCmdWho(c);
        return true;
    }
    return false;
}

// -----------------------------------------------------------------------------
// /help
// -----------------------------------------------------------------------------
void Lobby::executeCmdHelp(networking::Connection c) {
    addPendingMessage(c, "[LOBBY] Use the following commands: \n"
    "───────────────[ HELP ]───────────────\n"
    "  /name            - Change your user name\n"
    "  /create          - Create a new game )\n"
    "  /list            - List all public game session rooms\n"
    "  /join            - Join an existing session room by invite code\n"
    "  /leave           - Leave current game session room\n"
    "  /help            - Show help message\n"
    "──────────────────────────────────────");
}

// -----------------------------------------------------------------------------
// /name
// -----------------------------------------------------------------------------
void Lobby::executeCmdName(networking::Connection c, const std::string& arg) {
    // 1. Validate input
    if (auto err = validateNameRequest(arg)) {
        addPendingMessage(c, *err);
        return;
    }
    const bool wasUnnamed = unnamedConnections_.count(c) > 0;
    // 2. Update user state
    if (!setUserName(c, arg)) {
        // User not found → they were unnamed → create named user
        addUser(c, arg);
    }
    // 3. Output messages
    addPendingMessage(c, "[NAME] Your username is set to: " + arg);
    // If they were newly added
    if (wasUnnamed) {
        broadcastMessage("[NAME] " + arg + " joined the lobby.");
    }
    broadcastMessage(getOnlineUsersList());
}

// -----------------------------------------------------------------------------
// /who
// -----------------------------------------------------------------------------
void Lobby::executeCmdWho(networking::Connection c) {
    addPendingMessage(c, getOnlineUsersList());
}

// -----------------------------------------------------------------------------
// /lobby and chat
// -----------------------------------------------------------------------------
