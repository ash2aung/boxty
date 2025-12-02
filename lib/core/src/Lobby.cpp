#include "Lobby.h"
#include "TimeStamp.h"

#include <random>
#include <sstream>
#include <algorithm>
#include <optional>
#include <cctype>
#include <iostream>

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

void
Lobby::bindGemCallbacks() {
    gem_->addPendingMessage = [this](networking::Connection c, const std::string& text) {
        this->addPendingMessage(c, text);
    };
    gem_->broadcastToLobby = [this](const std::string& text) {
        this->broadcastMessage(text);
    };
    gem_->getUserName = [this](networking::Connection c) -> std::optional<std::string> {
        auto it = registeredConnections_.find(c);
        if (it != registeredConnections_.end())
            return it->second.getName();
        return std::nullopt;
    };
    gem_->setUserName(&registeredConnections_);
}

// ============================================================================
//  Name Validation Helpers
// ============================================================================
void
Lobby::rejectCommandBeforeNaming(Connection c) {
    addPendingMessage(c, "[ERROR] Please enter your username first.");
}

std::optional<std::string>
Lobby::validateNameRequest(const std::string& name) const {
    if (name.empty())
        return "[NAME] Usage: /name <username>";
    if (!isNameValid(name))
        return "[NAME] Invalid username. Only letters and numbers (A–Z, 0–9) are allowed.";
    if (isNameTaken(name))
        return "[NAME] Sorry, that name is taken.";
    if (name.length() > 10)
        return "[NAME] Sorry, usernames need to be 10 characters or less.";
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
    broadcastMessage("[INFO] " + name + " left the lobby.");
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
    std::string list = "[WHO] Online: ";
    bool first = true;
    for (const auto& [_, user] : registeredConnections_) {
        if (!first) list += ", ";
        first = false;
        std::string room = user.getDisplayRoomID();
        if (gem_ && gem_->sessionExists(room))
            if (!gem_->isSessionPublic(room))
                room = "PRIVATE";
        list += user.getName() + " [" + room + "]";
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
    return gem_->listActivePublicSessionCodes();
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
        if (gem_->isInSession(kv.first) && gem_->isLobbyMuted(kv.first)) {
            continue;
        }
        addPendingMessage(kv.first, text);
    }
}

// TODO IOMANAGER HYBRID
void
Lobby::onConnect(Connection c) {
    // connect GameSessionManager to namedUsers_
    //gem_->setNamedUsers(&namedUsers_);
    // Registers a callback function for the GameSessionManager,
    // allowing it to retrieve the current user's username
    // (also used to display usernames when users enter or leave a room)
    bindGemCallbacks();
    unregisteredConnections_.insert(c);
    addPendingMessage(c, "[SYSTEM] Welcome! \n[SYSTEM] Use '/help' to see a list of available commands.");
    addPendingMessage(c, "[NAME] Please enter your username:");
    //addPendingMessage(c, getOnlineUsersList());
}

// TODO IOMANAGER HYBRID
void
Lobby::onDisconnect(Connection c) {
    // When a user disconnects directly, closeSessionIfOwner() is executed once to close the session,
    // regardless of whether the user is actually a game session owner.
    // This technically triggers an error message "[ERROR] Only Owner can close the current session" if user is not owning any session,
    // but since the user has already disconnected, they will not receive it.
    // The purpose is to ensure, in a simple way, that any session owned by a disconnected user is properly closed and destroyed.
    // Similarly, when a user disconnects, they automatically leave the session.
    gem_->leaveSession(c);
    if (unregisteredConnections_.erase(c) > 0) { return; }
    removeRegisteredUser(c);
    gem_->onDisconnect(c);
}

void
Lobby::splitUserInput(
    const std::string& input,
    std::string& outCmd,
    std::string& outArgs) {
    std::string trimmed = trimWhitespace(input);
    if (!trimmed.empty() && trimmed[0] == '/') {
        std::istringstream iss(trimmed);
        iss >> outCmd;
        std::getline(iss, outArgs);
        outArgs = trimWhitespace(outArgs);
        std::transform(outCmd.begin(), outCmd.end(), outCmd.begin(),
                       [](unsigned char c){ return std::tolower(c); });
    }
    else {
        outCmd.clear();
        outArgs = trimmed;
    }
}

// TODO IOMANAGER
bool
Lobby::onMessage(Connection c, const std::string& text)  {
    std::string cmd, args;
    splitUserInput(text, cmd, args);
    if (isUnregistered(c)) { // user is not registered, using '/' commands is not allowed
        if (!text.empty() && text[0] == '/') {
            rejectCommandBeforeNaming(c);
            return true;
        }
        executeCmdName(c, text);
        return true;
    }
    if (isRenaming(c)) { // user is in the process of renaming
        renaming_.erase(c);
        executeCmdName(c, args);
        return true;
    }
    if (gem_->isCreating(c)) { // user is in the process of creating
        gem_->executeCmdCreate(c, args);  // pass args only
        return true;
    }
    if (gem_->isJoining(c)) {
        gem_->executeCmdJoin(c, args); // pass args only
        return true;
    }
    if (gem_->isRestarting(c)) {
        gem_->handleRestartConfirmation(c, args);
        return true;
    }
    if (!cmd.empty())
        return router_->route(c, cmd, args);
    if (gem_->isInSession(c))
        gem_->executeCmdRoomChat(c, text);
    else
        executeCmdLobbyChat(c, text);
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

// -----------------------------------------------------------------------------
// /help
// -----------------------------------------------------------------------------
void Lobby::executeCmdHelp(networking::Connection c) {
    if (gem_->isInSession(c)) {
        gem_->executeCmdGameHelp(c); // When in session specific commands, along with regular commands
        return;
    }
    std::string name = "(unregistered)";
    if (auto it = registeredConnections_.find(c); it != registeredConnections_.end()) {
        name = it->second.getName();
    }
    TIMESTAMP_OUT("[INFO] User:" << name << " | Use command | /help");

    addPendingMessage(c, "[HELP] Use the following commands: \n"
    " [Help Commands]                            \n"
    "  /name            - Change your user name\n"
    "  /create          - Create a new game\n"
    "  /join            - Join an existing game by invite code\n"
    "  /list            - List all public game session rooms\n"
    "  /help            - Show help message");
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

    // Handle invalid name
    if (auto err = validateNameRequest(nameCandidate)) {
        addPendingMessage(c, *err);
        addPendingMessage(c, "[NAME] Please enter your new username:");
        return;
    }

    std::string oldName = "";
    if (auto it = registeredConnections_.find(c); it != registeredConnections_.end()) {
        oldName = it->second.getName();
    }

    TIMESTAMP_OUT("[INFO] User:" << (oldName.empty() ? "(unregistered)" : oldName)
                                 << " | Use command | /name");

    auto result = applyUserName(c, nameCandidate);

    if (oldName != nameCandidate) {
        TIMESTAMP_OUT("[INFO] User name changed: "
                      << (oldName.empty() ? "(unregistered)" : oldName)
                      << " -> " << nameCandidate);
    }

    if (result == Lobby::NameChangeResult::NewlyRegistered) {
        announceUserJoined(nameCandidate);
    }
    else if (result == Lobby::NameChangeResult::Renamed) {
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
void
Lobby::executeCmdLobbyChat(networking::Connection c, const std::string& text) {
    // In theory will never happen, but kept as a guard (race cases)
    User* user = getUser(c);
    if (!user)
        return;
    std::string userName = user->getName();
    const std::string line = "[LOBBY] " + userName + ": " + text;
    broadcastMessage(line);
}
