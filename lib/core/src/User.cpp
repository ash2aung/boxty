#include "User.h"

// 10-15-25 - tga
// Decoupling Networking::Connection from User

//    Altered to allow for Stub/Testing 10-15-25 by tga
/*
User::User(networking::Connection c)
    : connection_(c), name_(""), roomID_("LOBBY"), visibility_(RoomVisibility::PUBLIC) {}

User::User(networking::Connection c, std::string_view name)
    : connection_(c), name_(name), roomID_("LOBBY"), visibility_(RoomVisibility::PUBLIC) {}

User::User(networking::Connection c, std::string_view name, std::string_view roomID)
    : connection_(c), name_(name), roomID_(roomID), visibility_(RoomVisibility::PUBLIC) {}

User::User(networking::Connection c, std::string_view name, std::string_view roomID, const RoomVisibility &visibility)
    : connection_(c), name_(name), roomID_(roomID), visibility_(visibility) {}
*/

// These are offline constructors (for testing purposes)
User::User(std::string_view name, UserRole role)
    : connection_(std::nullopt),
      name_(name),
      roomID_("LOBBY"),
      visibility_(RoomVisibility::PUBLIC),
      role_(role) {}

User::User(std::string_view name,
           std::string_view roomID,
           RoomVisibility visibility,
           UserRole role)
    : connection_(std::nullopt),
      name_(name),
      roomID_(roomID),
      visibility_(visibility),
      role_(role) {}

// There are online constructors (for real use)
User::User(networking::Connection c, UserRole role)
    : connection_(c),
      name_(""),
      roomID_("LOBBY"),
      visibility_(RoomVisibility::PUBLIC),
      role_(role) {}

User::User(networking::Connection c, std::string_view name, UserRole role)
    : connection_(c),
      name_(name),
      roomID_("LOBBY"),
      visibility_(RoomVisibility::PUBLIC),
      role_(role) {}

User::User(networking::Connection c, std::string_view name, std::string_view roomID, UserRole role)
    : connection_(c),
      name_(name),
      roomID_(roomID),
      visibility_(RoomVisibility::PUBLIC),
      role_(role) {}

User::User(networking::Connection c,
           std::string_view name,
           std::string_view roomID,
           const RoomVisibility& visibility,
           UserRole role)
    : connection_(c),
      name_(name),
      roomID_(roomID),
      visibility_(visibility),
      role_(role) {}

// Getters
std::string
User::getName() const noexcept {
    return name_;
}

std::string
User::getRoomID() const noexcept {
    if (visibility_ == RoomVisibility::PRIVATE) {
        return "Private";
    }
    return roomID_;
}

// ALtered to allow std::optional for Stubs/Testing
RoomVisibility
User::getVisibility() const noexcept {
    return visibility_;
}

// TODO: Is this still active?
std::string
User::getRealRoomID() const noexcept {
    return roomID_;
}

UserRole
User::getRole() const noexcept {
     return role_;
}

bool
User::isConnected() const noexcept {
    return connection_.has_value();
}

std::optional<networking::Connection>
User::getConnection() const noexcept {
    return connection_;
}
std::string
User::getUserGroup() const noexcept {
    return UserGroup_;
}

// Setters
void 
User::setName(std::string_view name) {
    name_ = name;
}

void 
User::setRoomID(std::string_view roomID) {
    roomID_ = roomID;
}

void
User::setVisibility(const RoomVisibility &visibility) {
    visibility_ = visibility;
}

void 
User::setUserGroup(std::string_view group) {
    UserGroup_ = group;
}

void
User::setRole(UserRole role) noexcept {
    role_ = role;
}

void
User::setConnection(networking::Connection c) {
    connection_ = c;
}

std::string User::getDisplayRoomID() const noexcept {
    if (roomID_ == "LOBBY") return "Lobby";
    if (visibility_ == RoomVisibility::PRIVATE) return "Private";
    return roomID_;
}