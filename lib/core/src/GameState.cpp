#include "GameState.h"
#include "GameEngine.h"

namespace game {

GameState::GameState(std::string_view gameName)
    : name_(gameName) {
    initializeDefaultState();
}

void GameState::initializeDefaultState() noexcept {

}

}
