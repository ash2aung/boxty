#include "GameSession.h"
#include <random>
#include <sstream>
#include <algorithm>
#include <cctype>

GameSession::GameSession(std::string code, Connection owner, int maxPlayers, int maxRounds, RoomVisibility visibility)
  : code_(std::move(code)), owner_(owner), maxPlayers_(maxPlayers), maxRounds_(maxRounds), gameState_(code), visibility_(visibility) {
    players_.insert(owner_);
}

void GameSession::setVisibility(RoomVisibility v) {
    visibility_ = v;
}

RoomVisibility GameSession::visibility() const {
    return visibility_;
}
