#include "Lobby.h"
#include <random>
#include <sstream>
#include <algorithm>
#include <optional>
#include <cctype>

using networking::Connection;
using networking::Message;

std::string Lobby::trimWhitespace(std::string s) {
    auto not_space = [](unsigned char ch){ return !std::isspace(ch); };
    s.erase(s.begin(), std::find_if(s.begin(), s.end(), not_space));
    s.erase(std::find_if(s.rbegin(), s.rend(), not_space).base(), s.end());
    return s;
}

bool Lobby::isValidName(const std::string& name) const {
    return !name.empty();
}

bool Lobby::isNameTaken(const std::string& name) const {
    for (const auto& [_, user] : namedUsers_) {
        if (user.getName() == name) return true;
    }
    return false;
}

std::string Lobby::getOnlineUsersList() const {
    std::string s = "[LOBBY] Online: ";
    bool first = true;
    for (const auto& [_, user] : namedUsers_) {
        if (!first) s += ", ";
        s += user.getName() + " [" + user.getRoomID() + "]";
        first = false;
    }
    if (first) s += "(none)";
    return s;
}

void Lobby::addPendingMessage(Connection c, const std::string& text) {
    Message m;
    m.connection = c;
    m.text = text;
    pending_.push_back(std::move(m));
}

void Lobby::broadcastMessage(const std::string& text) {
    for (const auto& kv : namedUsers_) {
        // If a user is in a game room and has mute enabled, lobby messages will not be sent to them (commands remain functional).
        if (gsm_.isInSession(kv.first) && gsm_.isLobbyMuted(kv.first)) {
            continue;
        }
        addPendingMessage(kv.first, text);
    }
}

// Used in chatserver.cpp onConnect
void Lobby::onConnect(Connection c) {
    // connect GameSessionManager to namedUsers_
    gsm_.setNamedUsers(&namedUsers_);  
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
void Lobby::onDisconnect(Connection c) {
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

// Used in chatserver.cpp processMessages 
bool Lobby::onMessage(Connection c, const std::string& text) {
    gsm_.addPendingMessage = [this](Connection cc, const std::string& t){ this->addPendingMessage(cc, t); };
    gsm_.broadcastToLobby   = [this](const std::string& t){ this->broadcastMessage(t); };
    gsm_.getUserName = [this](Connection cc) -> std::optional<std::string> {
    if (auto it = namedUsers_.find(cc); it != namedUsers_.end())
        return std::optional<std::string>(it->second.getName());
    return std::nullopt;
    };
    
    if (unnamedConnections_.count(c)) {
        std::string candidate = trimWhitespace(text);

        if (!isValidName(candidate)) {
            addPendingMessage(c, "[LOBBY] Invalid name. Please enter a non-empty username:");
            return true;
        }
        if (isNameTaken(candidate)) {
            addPendingMessage(c, "[LOBBY] Sorry, that name is taken. Please choose another:");
            return true;
        }

        User u(candidate);
        u.setConnection(c);
        namedUsers_.emplace(c, std::move(u));

        // User Integration (tga)
        //namedUsers_.emplace(c, User(c, candidate));

        unnamedConnections_.erase(c);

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
    }
    return false;
}

std::optional<std::string> Lobby::getName(networking::Connection c) const {
    if (auto it = namedUsers_.find(c); it != namedUsers_.end()) return it->second.getName();
    return std::nullopt;
}

// In chatserver.cpp processMessages, if user input returns false (If the input is not any command), treat them as regular chat messages instead.
void Lobby::chat(networking::Connection c, const std::string& text) {
    auto it = namedUsers_.find(c);
    if (it == namedUsers_.end()) return;
    const std::string line = "[ROOM " + it->second.getRoomID() + "] " + it->second.getName() + ": " + text;
    broadcastMessage(line);
}

std::vector<std::string> Lobby::listActiveSessionCodes() const {
    return gsm_.listActiveSessionsCodes();
}

std::vector<std::string> Lobby::listActivePublicSessionCodes() const {
    return gsm_.listActivePublicSessionCodes();
}

// Pending messages to server.send in chatserver.cpp
void Lobby::exportPendingMessages(std::deque<Message>& outbox) {
    while (!pending_.empty()) {
        outbox.push_back(std::move(pending_.front()));
        pending_.pop_front();
    }
}


bool Lobby::handleLocalCommand(Connection c, const std::string& text) {
    std::istringstream iss(text);
    std::string cmd;
    iss >> cmd;

    std::string arg;
    std::getline(iss, arg);
    arg = trimWhitespace(arg);

    if (cmd == "/help") {
        addPendingMessage(c,
 "───────────────[ HELP ]───────────────\n"
 "/name <username>  - Set or change your display name\n"
 "/list             - List active sessions\n"
 "/create [public|private] - Create a new game session\n"
 "/join <code>      - Join an existing session\n"
 "/leave            - Leave your current session\n"
 "/help             - Show this help menu\n"
 "──────────────────────────────────────");
        return true;
    }

    else if (cmd == "/name") {
        if (arg.empty()) {
            addPendingMessage(c, "[LOBBY] Usage: /name <username>");
            return true;
        }
        if (isNameTaken(arg)) {
            addPendingMessage(c, "[LOBBY] Sorry, that name is taken. Please choose another:");
            return true;
        }

        auto it = namedUsers_.find(c);
        if (it != namedUsers_.end()) {
            std::string old = it->second.getName();
            it->second.setName(arg);
            // allows for name changes; refreshes list for all Users
            broadcastMessage(getOnlineUsersList());
        } else {
            User u(arg);                 // ✅ fixed line
            u.setConnection(c);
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

