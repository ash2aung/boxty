#include "GameSession.h"
#include <random>
#include <sstream>
#include <algorithm>
#include <cctype>

GameSession::GameSession(std::string code, Connection owner, RoomVisibility visibility)
  : code_(std::move(code)), owner_(owner), visibility_(visibility), gameState_(code) {
    players_.insert(owner_);
}

void GameSession::setVisibility(RoomVisibility v) {
    visibility_ = v;
}

RoomVisibility GameSession::visibility() const {
    return visibility_;
}