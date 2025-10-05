#pragma once

#include "Server.h"
#include <unordered_map>
#include <unordered_set>
#include <deque>
#include <string>
#include <optional>

namespace networking {
    class Broadcaster {
        public:
        explicit Broadcaster(const std::unordered_map<Connection, std::string, ConnectionHash>& namedUsers);
        void addPendingMessage(networking::Connection c, const std::string& text);
        void broadcastMessage(const std::string& text);
        void broadcastMessageTo(const std::vector<Connection>& targets, const std::string& text);
        void exportPendingMessages(std::deque<networking::Message>& outbox);

        private:
        const std::unordered_map<Connection, std::string, ConnectionHash> namedUsers_;
        std::deque<networking::Message> pending_;
    };
}