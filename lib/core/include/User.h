#pragma once

#include "Server.h"
#include "RoomVisibility.h"

#include <string>

class User {
public:
    explicit User(networking::Connection c);
    User(networking::Connection c, const std::string& name);
    User(networking::Connection c, const std::string& name, const std::string& roomID);
    User(networking::Connection c, const std::string& name, const std::string& roomID, const RoomVisibility &visibility);

    std::string getName() const;
    std::string getRoomID() const;
    RoomVisibility getVisibility() const;

    void setName(const std::string& name);
    void setRoomID(const std::string& roomID);
    void setVisibility(const RoomVisibility &visibility);


private:
    networking::Connection connection_;
    std::string name_;
    std::string roomID_;
    RoomVisibility visibility_;

    std::string getRealRoomID() const;
};