#include "User.h"

// To retrieve User data
std::string_view User::id() const noexcept {
    return id_;
}
std::string_view User::name() const noexcept {
    return name_;
}

void User::setName(std::string_view n) {
    name_ = n;
}

// Connected Member Functions
// Possible need / benefit?

// User::SetRole()
// This will need to be implemented if we add Spectator later

UserRole User::role() const noexcept() {
    return role_;
}

