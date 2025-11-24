#include "Broadcaster.h"

namespace networking {
    Broadcaster::Broadcaster(const std::unordered_map<Connection, std::string, ConnectionHash>& namedUsers) : registeredUsers_(namedUsers) {}
    
    void Broadcaster::addPendingMessage(Connection c, const std::string& text) {
    Message m;
    m.connection = c;
    m.text = text;
    pending_.push_back(std::move(m));
    }

    void Broadcaster::broadcastMessage(const std::string& text) {
        for (const auto& [connection, _] : namedUsers_) {
            addPendingMessage(connection, text);
        }
    }

    void Broadcaster::broadcastMessageTo(const std::vector<Connection>& targets, const std::string& text) {
        for (const auto& connection : targets) {
            if (namedUsers_.find(connection) != namedUsers_.end()) {
                addPendingMessage(connection, text);
            }
        }
    }

    void Broadcaster::exportPendingMessages(std::deque<Message>& outbox) {
        while (!pending_.empty()) {
            outbox.push_back(std::move(pending_.front()));
            pending_.pop_front();
        }
    }
}