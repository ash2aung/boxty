#pragma once

#include "Server.h"
#include "RoomVisibility.h"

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
};

class User {
public:
    explicit User(networking::Connection c);
    User(networking::Connection c, std::string_view name);
    User(networking::Connection c, std::string_view name, std::string_view roomID);
    User(networking::Connection c, std::string_view name, std::string_view roomID, const RoomVisibility &visibility);
  
    // TODO: See if the following should be left in
    // explicit User(std::string id, std::string name): id_(std::move(id)), name_(std::move(name)) {}
    // std::optional<PlayerState> player;
    // std::optional<SpectatorState> spectator;
    // UserRole getRole() const noexcept;
  
    ~User() = default;

    std::string getName() const noexcept;
    std::string getRoomID() const noexcept;
    networking::Connection getConnection() const noexcept;
    RoomVisibility getVisibility() const noexcept;
 
    void setName(std::string_view name);
    void setRoomID(std::string_view roomID);
    void setVisibility(const RoomVisibility &visibility);


private:
    std::string getRealRoomID() const noexcept;
  
    networking::Connection connection_;
    std::string name_;
    std::string roomID_;
    RoomVisibility visibility_;
    // UserRole role_; 
};