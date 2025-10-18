#pragma once

#include "../../core/include/GameEngine.h"
#include "../../adapters/include/Server.h"
#include "../../core/include/User.h"
#include <unordered_map>
#include <functional>
#include <optional>
#include <vector>
#include <string>

namespace networking {
    struct Connection;
    struct ConnectionHash;
}
// TODO: Refactor to use composition instead of inheritance
// I did this because ISessionAdapter is a pure interface only virtual methods
class NetworkSessionAdapter : public ISessionAdapter {
public:
    NetworkSessionAdapter(
        std::function<void(networking::Connection, const std::string&)> addMessageFn,
        std::function<void(const std::string&)> broadcastFn,
        std::function<std::optional<std::string>(networking::Connection)> getNameFn,
        std::unordered_map<networking::Connection, User, networking::ConnectionHash>* namedUsers
    );

    bool start() override;
    void stop() override;

    std::vector<std::string> players() const override;
    void messageAll(const std::string&) override;
    void messageTo(const std::string&, const std::string&) override;

    void requestInput(const InputRequest& req) override;
    std::optional<std::string> readLatestInput(const std::string&) override;
    void recordInput(const std::string&, const std::string&);

private:
    std::function<void(networking::Connection, const std::string&)> addPendingMessage_;
    std::function<void(const std::string&)> broadcastToLobby_;
    std::function<std::optional<std::string>(networking::Connection)> getUserName_;
    std::unordered_map<networking::Connection, User, networking::ConnectionHash>* namedUsers_;
    std::unordered_map<std::string, std::string> latestInputs_;
};

