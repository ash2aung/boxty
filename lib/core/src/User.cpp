#include "User.h"

User::User(networking::Connection c)
    : connection_(c), name_(""), roomID_("LOBBY"), visibility_(RoomVisibility::PUBLIC) {}

User::User(networking::Connection c, std::string_view name)
    : connection_(c), name_(name), roomID_("LOBBY"), visibility_(RoomVisibility::PUBLIC) {}

User::User(networking::Connection c, std::string_view name, std::string_view roomID)
    : connection_(c), name_(name), roomID_(roomID), visibility_(RoomVisibility::PUBLIC) {}

User::User(networking::Connection c, std::string_view name, std::string_view roomID, const RoomVisibility &visibility)
    : connection_(c), name_(name), roomID_(roomID), visibility_(visibility) {}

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

networking::Connection 
User::getConnection() const noexcept {
    return connection_;
}

RoomVisibility
User::getVisibility() const noexcept {
    return visibility_;
}

std::string
User::getRealRoomID() const noexcept {
    return roomID_;
}

// UserRole 
// User::getRole() const noexcept() {
//     return role_;
// }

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

// User::SetRole()
// This will need to be implemented if we add Spectator later