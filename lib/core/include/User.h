#pragma once

#include "Server.h"
#include <optional>
#include <string>
#include <string_view>

// Someone who is connected to the server and has picked a name
class User {
public:
    // Without a connection, for a game that isn't on the network
    explicit User(std::string_view name);
    User(networking::Connection c, std::string_view name);

    const std::string& getName() const noexcept { return name_; }
    void setName(std::string_view name) { name_ = name; }

    std::optional<networking::Connection> getConnection() const noexcept { return connection_; }

private:
    std::optional<networking::Connection> connection_;
    std::string name_;
};
