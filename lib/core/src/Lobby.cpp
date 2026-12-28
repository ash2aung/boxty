#include "Lobby.h"
#include "CommandRouter.h"
#include "TimeStamp.h"
#include "WebCommands.h"

#include <algorithm>
#include <cctype>
#include <sstream>

using networking::Connection;
using networking::Message;

namespace {

constexpr size_t LONGEST_NAME = 10;
constexpr size_t LONGEST_CHAT = 500;

std::string trimWhitespace(std::string s) {
    auto not_space = [](unsigned char ch){ return !std::isspace(ch); };
    s.erase(s.begin(), std::find_if(s.begin(), s.end(), not_space));
    s.erase(std::find_if(s.rbegin(), s.rend(), not_space).base(), s.end());
    return s;
}

std::string toLower(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return std::tolower(c); });
    return s;
}

} // namespace

void Lobby::bindGemCallbacks() {
    gem_->addPendingMessage = [this](Connection c, const std::string& text) { addPendingMessage(c, text); };
    gem_->broadcastToLobby = [this](const std::string& text) { broadcastMessage(text); };
    gem_->getUserName = [this](Connection c) { return getName(c); };
    gem_->isWebClient = [this](Connection c) { return isWebClient(c); };
}

// ============================================================================
//  Names
// ============================================================================

std::optional<std::string>
Lobby::validateNameRequest(Connection c, const std::string& name) const {
    if (gem_->isInSession(c))
        return "You can't change your name while you are in a session.";
    if (name.empty())
        return "Usage: /name <username>";
    if (!std::all_of(name.begin(), name.end(), [](unsigned char ch) { return std::isalnum(ch); }))
        return "Invalid username. Only letters and numbers (A-Z, 0-9) are allowed.";
    if (name.length() > LONGEST_NAME)
        return "Sorry, usernames need to be 10 characters or less.";
    if (isNameTaken(c, name))
        return "Sorry, that name is taken.";
    return std::nullopt;
}

bool Lobby::isNameTaken(Connection c, const std::string& name) const {
    const std::string wanted = toLower(name);
    for (const auto& [other, user] : registeredConnections_) {
        if (other != c && toLower(user.getName()) == wanted) return true;
    }
    return gem_->isNameReserved(name);
}

std::optional<std::string>
Lobby::requestName(Connection c, const std::string& name) {
    if (auto problem = validateNameRequest(c, name)) return problem;
    unregisteredConnections_.erase(c);
    registeredConnections_.insert_or_assign(c, User(c, name));
    return std::nullopt;
}

void Lobby::restoreName(Connection c, const std::string& name) {
    for (auto it = registeredConnections_.begin(); it != registeredConnections_.end(); ++it) {
        if (it->second.getName() != name || it->first == c) continue;
        unregisteredConnections_.insert(it->first);
        registeredConnections_.erase(it);
        break;
    }
    unregisteredConnections_.erase(c);
    registeredConnections_.insert_or_assign(c, User(c, name));
}

std::optional<std::string>
Lobby::getName(Connection c) const {
    if (auto it = registeredConnections_.find(c); it != registeredConnections_.end()) return it->second.getName();
    return std::nullopt;
}

std::string
Lobby::getOnlineUsersList() const {
    std::string list = "[WHO] Online: ";
    bool first = true;
    for (const auto& [c, user] : registeredConnections_) {
        if (!first) list += ", ";
        first = false;
        list += user.getName() + " [" + gem_->roomOf(c) + "]";
    }
    if (first) list += "(none)";
    return list;
}

// ============================================================================
//  Messages
// ============================================================================

void Lobby::addPendingMessage(Connection c, const std::string& text) {
    pending_.push_back(Message{c, text});
}

void Lobby::broadcastMessage(const std::string& text) {
    for (const auto& [c, user] : registeredConnections_) {
        // Web clients have no lobby chat, and people in a session can mute it
        if (web_.contains(c) || gem_->isLobbyMuted(c)) continue;
        addPendingMessage(c, text);
    }
}

void Lobby::exportPendingMessages(std::deque<Message>& outbox) {
    std::move(pending_.begin(), pending_.end(), std::back_inserter(outbox));
    pending_.clear();
}

void Lobby::onConnect(Connection c) {
    bindGemCallbacks();
    unregisteredConnections_.insert(c);
    addPendingMessage(c, "[SYSTEM] Welcome! \n[SYSTEM] Use '/help' to see a list of available commands.");
    addPendingMessage(c, "[NAME] Please enter your username:");
}

void Lobby::onDisconnect(Connection c) {
    gem_->onDisconnect(c);
    const auto name = getName(c);
    registeredConnections_.erase(c);
    unregisteredConnections_.erase(c);
    renaming_.erase(c);
    const bool wasWeb = web_.erase(c) > 0;
    if (name && !wasWeb) broadcastMessage("[INFO] " + *name + " left the lobby.");
}

void Lobby::onMessage(Connection c, const std::string& text)  {
    // The network reads messages in groups, so the last ones of a connection can arrive after it closed.
    // Nobody would tell us again that it is gone, so it must not get a name or a seat now.
    if (!isUnregistered(c) && !registeredConnections_.contains(c)) return;
    if (webCommands_ && (web_.contains(c) || WebCommands::isHello(text))) {
        web_.insert(c);
        webCommands_->handle(c, text);
        return;
    }

    const std::string line = trimWhitespace(text);
    if (isUnregistered(c)) { // user is not registered, using '/' commands is not allowed
        if (line.starts_with('/')) addPendingMessage(c, "[ERROR] Please enter your username first.");
        else executeCmdName(c, line);
        return;
    }
    if (renaming_.erase(c) > 0) {
        executeCmdName(c, line);
        return;
    }
    if (gem_->isInConversation(c)) { // user is replying to a question, such as during /create
        gem_->continueConversation(c, line);
        return;
    }
    if (line.starts_with('/')) {
        std::istringstream words(line);
        std::string cmd, args;
        words >> cmd;
        std::getline(words, args);
        if (router_) router_->route(c, cmd, trimWhitespace(args));
        return;
    }
    if (gem_->isInSession(c)) gem_->executeCmdRoomChat(c, line);
    else executeCmdLobbyChat(c, line);
}

// -----------------------------------------------------------------------------
// Commands
// -----------------------------------------------------------------------------

void Lobby::executeCmdHelp(Connection c) {
    if (gem_->isInSession(c)) {
        gem_->executeCmdGameHelp(c); // the commands that are useful inside a session
        return;
    }
    addPendingMessage(c, "[HELP] Commands:\n"
    "  /create              - Create a new game\n"
    "  /join <invite code>  - Join a game\n"
    "  /list                - List the public sessions\n"
    "  /name <new name>     - Change your username\n"
    "  /who                 - Show who is online\n"
    "  /help                - Show this message\n"
    " Anything else you type is sent to everyone in the lobby.");
}

void Lobby::executeCmdName(Connection c, const std::string& nameCandidate) {
    const auto oldName = getName(c);
    if (nameCandidate.empty() && oldName) {
        renaming_.insert(c);
        addPendingMessage(c, "[NAME] Please enter your new username:");
        return;
    }
    if (auto problem = requestName(c, nameCandidate)) {
        addPendingMessage(c, "[NAME] " + *problem);
        if (!oldName) addPendingMessage(c, "[NAME] Please enter your username:");
        return;
    }
    if (oldName) addPendingMessage(c, "[NAME] Your username is now: " + nameCandidate);
    else broadcastMessage("[LOBBY] " + nameCandidate + " joined the lobby.");
    broadcastMessage(getOnlineUsersList());
}

void Lobby::executeCmdWho(Connection c) {
    addPendingMessage(c, getOnlineUsersList());
}

void Lobby::executeCmdLobbyChat(Connection c, const std::string& text) {
    const auto name = getName(c);
    if (!name || text.empty()) return;
    if (text.size() > LONGEST_CHAT) {
        addPendingMessage(c, "[ERROR] That message is too long.");
        return;
    }
    broadcastMessage("[LOBBY] " + *name + ": " + text);
}
