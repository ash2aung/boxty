#include "GameSession.h"
#include <random>
#include <sstream>
#include <algorithm>
#include <cctype>
#include <iostream>

GameSession::GameSession(std::string code, 
    Connection owner,
    std::shared_ptr<const GameSpecification> spec, 
    int maxPlayers, int maxRounds, 
    RoomVisibility visibility)
  : code_(std::move(code)), owner_(owner), spec_(std::move(spec)), 
    gameState_(spec_),maxPlayers_(maxPlayers), maxRounds_(maxRounds), 
    visibility_(visibility){
        players_.insert(owner_);
}

void GameSession::setVisibility(RoomVisibility v) {
    visibility_ = v;
}

RoomVisibility GameSession::visibility() const {
    return visibility_;
}
