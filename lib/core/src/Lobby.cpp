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

User* Lobby::getUser(Connection c) {
    auto it = registeredConnections_.find(c);
    return (it != registeredConnections_.end()) ? &it->second : nullptr;
}

// TODO Centralize in IOMANAGER
std::string Lobby::trimWhitespace(std::string s) {
    auto not_space = [](unsigned char ch){ return !std::isspace(ch); };
    s.erase(s.begin(), std::find_if(s.begin(), s.end(), not_space));
    s.erase(std::find_if(s.rbegin(), s.rend(), not_space).base(), s.end());
    return s;
}

bool
Lobby::isRenaming(networking::Connection c) const {
    return renaming_.contains(c);
}

void Lobby::bindGemCallbacks() {
    gem_.addPendingMessage = [this](Connection c, const std::string& s) {
        addPendingMessage(c, s);
    };
    gem_.broadcastToLobby = [this](const std::string& s) {
        broadcastMessage(s);
    };
    gem_.getUserName = [this](Connection c) -> std::optional<std::string> {
        if (auto it = registeredConnections_.find(c); it != registeredConnections_.end())
            return it->second.getName();
        return std::nullopt;
    };
    gem_.setNamedUsers(&registeredConnections_);
}

// ============================================================================
//  Name Validation Helpers
// ============================================================================
void
Lobby::rejectCommandBeforeNaming(Connection c) {
    addPendingMessage(c, "[LOBBY] Please enter your username first (just type it, do not use commands).");
}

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
    for (const auto& [_, user] : registeredConnections_) {
        if (toLower(user.getName()) == nameLower) {
            return true;
        }
    }
    return false;
}

// ============================================================================
//  User Related
// ============================================================================
bool Lobby::removeRegisteredUser(Connection c) {
    // If user was unregistered, remove and stop
    if (unregisteredConnections_.erase(c) > 0)
        return true; // unregistered user removed, nothing to broadcast

    // If user is registered, remove them from namedUsers_
    auto it = registeredConnections_.find(c);
    if (it == registeredConnections_.end())
        return false; // nothing to remove

    std::string name = it->second.getName();
    registeredConnections_.erase(it);

    // Broadcast that the user left
    broadcastMessage("[LOBBY] " + name + " left the lobby.");
    broadcastMessage(getOnlineUsersList());

    return true;
}

Lobby::NameChangeResult
Lobby::applyUserName(Connection c, const std::string& name) {
    if (setUserName(c, name)) {
        renaming_.erase(c);
        return NameChangeResult::Renamed;
    }
    addRegisteredUser(c, name);
    return NameChangeResult::NewlyRegistered;
}

bool
Lobby::isUnregistered(networking::Connection c) const {
    return unregisteredConnections_.contains(c) > 0;
}

std::optional<std::string>
Lobby::getName(networking::Connection c) const {
    if (auto it = registeredConnections_.find(c); it != registeredConnections_.end()) return it->second.getName();
    return std::nullopt;
}

std::string
 Lobby::getOnlineUsersList() const {
    std::string list = "[LOBBY] Online: ";
    bool first = true;
    for (const auto& [_, user] : registeredConnections_) {
        if (!first) list += ", ";
        list += user.getName() + " [" + user.getDisplayRoomID() + "]";
        first = false;
    }
    if (first) list += "(none)";
    return list;
}

bool Lobby::setUserName(networking::Connection c, const std::string& name) {
    auto it = registeredConnections_.find(c);
    if (it == registeredConnections_.end())
        return false;
    it->second.setName(name);
    return true;
}

void Lobby::addRegisteredUser(networking::Connection c, const std::string& name) {
    registeredConnections_.emplace(c, User(c, name, UserRole::Player)); //TODO User doesn't need to hold role anymore
    unregisteredConnections_.erase(c);
}

void Lobby::announceUserJoined(const std::string& name) {
    broadcastMessage("[LOBBY] " + name + " joined the lobby.");
    broadcastMessage(getOnlineUsersList());
}

// ============================================================================
//  TODO GAME ENGINE MANAGER - Currently both feed back all session codes, public or not
// ============================================================================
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
    for (const auto& kv : registeredConnections_) {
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
    bindGemCallbacks();
    unregisteredConnections_.insert(c);
    addPendingMessage(c, "[LOBBY] Welcome!\nPlease enter your username:");
    addPendingMessage(c, getOnlineUsersList());
}

// TODO IOMANAGER HYBRID
void
Lobby::onDisconnect(Connection c) {
    bindGemCallbacks();
    // When a user disconnects directly, closeSessionIfOwner() is executed once to close the session,
    // regardless of whether the user is actually a game session owner.
    // This technically triggers an error message "[ERROR] Only Owner can close the current session" if user is not owning any session,
    // but since the user has already disconnected, they will not receive it.
    // The purpose is to ensure, in a simple way, that any session owned by a disconnected user is properly closed and destroyed.
    // Similarly, when a user disconnects, they automatically leave the session.
    gem_.leaveSession(c);

    if (unregisteredConnections_.erase(c) > 0) { return; }
    removeRegisteredUser(c);
}

// TODO IOMANAGER
bool
Lobby::onMessage(Connection c, const std::string& text) {
    bindGemCallbacks();
    // If the user is newly joined / hasn't picked a valid username
    if (isUnregistered(c)) {
        if (!text.empty() && text[0] == '/') {
            rejectCommandBeforeNaming(c);
            return true;
        }
        executeCmdName(c, text);
        return true;
    }
    // If in Create state
    if (gem_.isCreating(c)) { // If the user is currently creating a game room
        gem_.executeCmdCreate(c, text);
        return true;
    }
    // If in Joining state
    if (gem_.isJoining(c)) { // If the user is currently joining a game room
        gem_.executeCmdJoin(c, text);
        return true;
    }
    if (isRenaming(c)) {
        renaming_.erase(c);
        executeCmdName(c, text);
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
    // TODO Split between Lobby and GEM chat
    if (!gem_.isInSession(c))
        executeLobbyChat(c, text);
    //else
        //executeRoomChat(c, text);
    return true;
}

// TODO IOMANAGER
void
Lobby::exportPendingMessages(std::deque<Message>& outbox) {
    while (!pending_.empty()) {
        outbox.push_back(std::move(pending_.front()));
        pending_.pop_front();
    }
}

// TODO COMMAND ROUTER
bool
Lobby::handleLocalCommand(Connection c, const std::string& text) {
    std::istringstream iss(text);
    std::string cmd;
    iss >> cmd;
    // normalizes command to lower case so if users type /Create or /CreAte it will still work
    std::transform(cmd.begin(), cmd.end(), cmd.begin(),
        [](unsigned char c) {return std::tolower(c); });
    // Extract arg
    std::string arg;
    std::getline(iss, arg);
    arg = trimWhitespace(arg);
    // Route to dispatcher
    return executeCommand(c, cmd, arg);
}

// TODO COMMAND ROUTER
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
void
Lobby::executeCmdName(networking::Connection c, const std::string& nameCandidate) {
    // If user typed "/name" with no args, we ask them for the new name
    if (nameCandidate.empty()) {
        renaming_.insert(c);
        addPendingMessage(c, "[NAME] Please enter your new username:");
        return;
    }
    if (auto err = validateNameRequest(nameCandidate)) {
        addPendingMessage(c, *err);
        return;
    }
    auto result = applyUserName(c, nameCandidate);
    if (result == Lobby::NameChangeResult::NewlyRegistered)
        announceUserJoined(nameCandidate);
    if (result == Lobby::NameChangeResult::Renamed) {
        addPendingMessage(c, "[NAME] Your username is now: " + nameCandidate);
        broadcastMessage(getOnlineUsersList());
    }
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
// TODO
void
Lobby::executeLobbyChat(networking::Connection c, const std::string& text) {
    // In theory will never happen, but kept as a guard (race cases)
    User* user = getUser(c);
    if (!user)
        return;

    const bool inRoom = gem_.isInSession(c);

    // TODO Move to GEM
    if (inRoom) {
        // Room Chat
        std::string roomID = user->getRealRoomID();
        const std::string line = "[ROOM " + roomID + "] " + user->getName() + ": " + text;
        gem_.sendToSession(roomID, line);
        return;
    }
    std::string userName = user->getName();
    const std::string line = "[LOBBY] " + userName + ": " + text;
    broadcastMessage(line);
}
