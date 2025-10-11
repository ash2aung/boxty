#pragma once
#include <string>
#include <string_view>
#include <optional>

// Roles a User can have within a session
// Allows a single User class with future implementation of Player vs Spectator later
enum class UserRole { Player, Spectator };

// Default role for now
struct PlayerState {
    int score = 0;
    bool ready = false;
};

// Future implementation
struct SpectatorState {
    bool muted = false;
}


// The User class
// Stores information for the User (which for now is just as a Player)
// Can later implement Spectator if wanted
class User {
public:
    explicit User(std::string id, std::string name): id_(std::move(id)), name_(std::move(name)) {}
    virtual ~User() = default;

    // Identity
    std::string_view id() const noexcept;
    std::string_view name() const noexcept;
    void setName(std::string_view n);

    // Connection

    // Roles
    // future implementation of setRole() once Spectator is an option
    UserRole role() const noexcept;

    // Role States as std::optional
    std::optional<PlayerState> player;
    std::optional<SpectatorState> spectator;

private:
    std::string id_;
    std::string name_;
    bool connected_ = true; // 
    UserRole role_ = UserRole::Player; // default set to Player
};