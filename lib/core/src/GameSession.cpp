#include "GameSession.h"
#include <random>
#include <sstream>
#include <algorithm>
#include <cctype>
#include <iostream>

GameSession::GameSession(std::string code, 
    Connection owner,
    // std::shared_ptr<const GameSpecification> spec,
    //int minPlayers,
    int maxPlayers,
    int maxRounds,
    bool roomVisibility)
  : code_(std::move(code)), owner_(owner), /*spec_(std::move(spec)), */
    /*gameState_(spec_),*/ /*minPlayers_(minPlayers),*/ maxPlayers_(maxPlayers),
    maxRounds_(maxRounds),
    roomVisibility_(roomVisibility){
        players_.insert(owner_);
}

void GameSession::setRoomVisibility(bool v) {
    roomVisibility_ = v;
}

bool GameSession::getRoomVisibility() const {
    return roomVisibility_;
}
