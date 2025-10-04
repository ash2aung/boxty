#pragma once

#include "Server.h"
#include <unordered_map>
#include <unordered_set>
#include <deque>
#include <string>
#include <optional>

class Lobby {
public:
    void onConnect(networking::Connection c);
    void onDisconnect(networking::Connection c);
    bool onMessage(networking::Connection c, const std::string& text);
    void exportPendingMessages(std::deque<networking::Message>& outbox);

    std::optional<std::string> getName(networking::Connection c) const;
    void chat(networking::Connection c, const std::string& text);

private:
    //std::string genDefaultName();
    std::string getOnlineUsersList() const;
    void addPendingMessage(networking::Connection c, const std::string& text);
    void broadcastMessage(const std::string& text);

    std::unordered_set<networking::Connection, networking::ConnectionHash> unnamedConnections_;
    std::unordered_map<networking::Connection, std::string, networking::ConnectionHash> namedUsers_;
    std::deque<networking::Message> pending_;

    static std::string trimWhitespace(std::string s);
    bool isNameTaken(const std::string& name) const;
    bool isValidName(const std::string& name) const;
};
