#pragma once
#include "RoomVisibility.h"

class GameEngine{
public:
    RoomVisibility getRoomVisibility() const;
    void setRoomVisibility(const RoomVisibility &visibility);
    
private:
    RoomVisibility visibility_;
};