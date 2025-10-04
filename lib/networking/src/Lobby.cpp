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
    for (const auto& [_, n] : namedUsers_) {
    if (n == name) return true;
    }
    return false;
}

std::string Lobby::getOnlineUsersList() const {
    std::string s = "[LOBBY] Online: ";
    bool first = true;
    for (const auto& [_, name] : namedUsers_) {
        if (!first) s += ", ";
        s += name;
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
        addPendingMessage(kv.first, text);
    }
}

void Lobby::onConnect(Connection c) {
    unnamedConnections_.insert(c);
    addPendingMessage(c, "[LOBBY] Welcome!\nPlease enter your username:");
    addPendingMessage(c, getOnlineUsersList());
}

void Lobby::onDisconnect(Connection c) {
    if (unnamedConnections_.erase(c) > 0) {return;}

    auto it = namedUsers_.find(c);
    if (it == namedUsers_.end()) return;
    const std::string name = it->second;
    namedUsers_.erase(it);
    
    broadcastMessage("[LOBBY] " + name + " left the lobby.");
    broadcastMessage(getOnlineUsersList());
}

bool Lobby::onMessage(Connection c, const std::string& text) {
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

        namedUsers_[c] = candidate;
        unnamedConnections_.erase(c);

        addPendingMessage(c, "[LOBBY] Your username is set to: " + candidate);
        addPendingMessage(c, "[LOBBY] Input /help for Command Information ");
        broadcastMessage("[LOBBY] " + candidate + " joined the lobby.");
        broadcastMessage(getOnlineUsersList());
        return true;
    }

    if (text == "/help") {
    addPendingMessage(c, "[LOBBY] Commands:\n"
                    "  /help    - Show help message\n"
                    "  /create  - (Create a game session room,        not implemented)\n"
                    "  /list    - (List all active game session rooms,not implemented)\n"
                    "  /join    - (Join in a game session room,       not implemented)\n"
                    "  /leave   - (Leave current game session room,   not implemented)");
        return true;
    }

    if (text == "/create" || text == "/list" ||
        text == "/join"   || text == "/leave") {
        addPendingMessage(c, "[LOBBY] Command not implemented yet.");
        return true;
    }


    return false;
}

std::optional<std::string> Lobby::getName(networking::Connection c) const {
    if (auto it = namedUsers_.find(c); it != namedUsers_.end()) return it->second;
    return std::nullopt;
}

void Lobby::chat(networking::Connection c, const std::string& text) {
    auto it = namedUsers_.find(c);
    if (it == namedUsers_.end()) return;
    const std::string line = /*= "[LOBBY] " +*/ it->second + ": " + text; // In the new version, it has been implemented in another way.
    broadcastMessage(line);
}

void Lobby::exportPendingMessages(std::deque<Message>& outbox) {
    while (!pending_.empty()) {
        outbox.push_back(std::move(pending_.front()));
        pending_.pop_front();
    }
}
