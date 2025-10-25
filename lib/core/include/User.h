#pragma once

#include "Server.h"
#include "RoomVisibility.h"
#include <string>
#include <string_view>
#include <optional>


// Forward declaration
class GameSession;

// TODO: Iteration 2: Sprint 2
// Unique UserID's
// Each user should have a unique identifier (UUID) for tracking and management purposes
// This can be generated when a user is created and should remain constant throughout their session
// Ensuring all unordered maps that hold Users via ID are updated to hold Users objects instead of strings

// TODO: Separate into UserRole later
// Roles a User can have within a session
// Allows a single User class with future implementation of Player vs Spectator later
enum class UserRole { Player, Spectator };

// TODO: Separate into UserRole later
// Default role for now
struct PlayerState {
    int score = 0;
    bool ready = false;
};

// TODO: Separate into UserRole later
// Future implementation
struct SpectatorState {
    bool muted = false;
};

class User {
public:
// These are offline constructors (for testing purposes)
    explicit User(std::string_view name, UserRole role = UserRole::Player);
    User(std::string_view name, std::string_view roomID, RoomVisibility visibility = RoomVisibility::PUBLIC, UserRole role = UserRole::Player);

// There are online constructors (for real use)
    explicit User(networking::Connection c, UserRole role = UserRole::Player);
    User(networking::Connection c, std::string_view name, UserRole role = UserRole::Player);
    User(networking::Connection c, std::string_view name, std::string_view roomID, UserRole role = UserRole::Player);
    User(networking::Connection c, std::string_view name, std::string_view roomID, const RoomVisibility& visibility, UserRole role = UserRole::Player);

//    Altered to allow for Stub/Testing 10-15-25 by tga
//    explicit User(networking::Connection c);
//    User(networking::Connection c, std::string_view name);
//    User(networking::Connection c, std::string_view name, std::string_view roomID);
//    User(networking::Connection c, std::string_view name, std::string_view roomID, const RoomVisibility &visibility);


    // Getters
    std::string getName() const noexcept;
    std::string getRoomID() const noexcept;
    std::string getDisplayRoomID() const noexcept;

    // TODO Remove - GameEngine (maybe out of scope)
    RoomVisibility getVisibility() const noexcept;
    std::string getUserGroup() const noexcept;
    UserRole getRole() const noexcept;
    // TODO: Is this still active?
    std::string getRealRoomID() const noexcept;
    // Connection
    bool isConnected() const noexcept;
    void setConnection(networking::Connection c);
    std::optional<networking::Connection> getConnection() const noexcept;

    // Setters
    void setName(std::string_view name);
    void setRoomID(std::string_view roomID);
    void setVisibility(const RoomVisibility& visibility);
    void setRole(UserRole role) noexcept;
    void setUserGroup(std::string_view group);

//    TODO: When UserRole::Spectator is active (??)
//    std::optional<PlayerState> player;
//    std::optional<SpectatorState> spectator;

private:
    std::optional<networking::Connection> connection_;
    std::string name_;
    std::string roomID_;
    RoomVisibility visibility_;
    UserRole role_;

//    Not needed
//    ~User() = default;

    // For multicasting to specific groups
    std::string UserGroup_;
};