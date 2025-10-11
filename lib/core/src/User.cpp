#include "User.h"

explicit User::User(networking::Connection c)
    : connection_(c), name_(""), roomID_("LOBBY"), visibility_(RoomVisibility::PUBLIC) {}

User::User(networking::Connection c, const std::string& name)
    : connection_(c), name_(name), roomID_("LOBBY"), visibility_(RoomVisibility::PUBLIC) {}

User::User(networking::Connection c, const std::string& name, const std::string& roomID)
    : connection_(c), name_(name), roomID_(roomID), visibility_(RoomVisibility::PUBLIC) {}

User::User(networking::Connection c, const std::string& name, const std::string& roomID, const RoomVisibility &visibility)
    : connection_(c), name_(name), roomID_(roomID), visibility_(visibility) {}

std::string 
User::getName() const {
    return name_;
}

std::string 
User::getRoomID() const {
    if (visibility_ == RoomVisibility::PRIVATE) {
        return "Private";
    }
    return roomID_;
}

RoomVisibility
User::getVisibility() const {
    return visibility_;
}

std::string
User::getRealRoomID() const {
    return roomID_;
}

void 
User::setName(const std::string& name) {
    name_ = name;
}

void 
User::setRoomID(const std::string& roomID) {
    roomID_ = roomID;
}

void
User::setVisibility(const RoomVisibility &visibility) {
    visibility_ = visibility;
}