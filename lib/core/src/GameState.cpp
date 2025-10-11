#include "GameState.h"
#include "GameEngine.h"

namespace game {

GameState::GameState(std::string_view gameName)
    : name_(gameName) {
    initializeDefaultState();
}

void GameState::initializeDefaultState() noexcept {
    constants_.clear();
    variables_.clear();
}

// Constants Management 
void GameState::setConstant(std::string_view key, const ConstantValue& value) {
    constants_[std::string(key)] = value;
}

void GameState::setConstant(std::string_view key, ConstantValue&& value) {
    constants_[std::string(key)] = std::move(value);
}

std::optional<ConstantValue> GameState::getConstant(std::string_view key) const {
    if (auto it = constants_.find(std::string(key)); it != constants_.end()) {
        return it->second;
    }
    return std::nullopt;
}

bool GameState::hasConstant(std::string_view key) const noexcept {
    return constants_.contains(std::string(key));
}


// Variables Management
void GameState::setVariable(std::string_view key, const VariableValue& value) {
    variables_[std::string(key)] = value;
}

void GameState::setVariable(std::string_view key, VariableValue&& value) {
    variables_[std::string(key)] = std::move(value);
}

std::optional<VariableValue> GameState::getVariable(std::string_view key) const {
    if (auto it = variables_.find(std::string(key)); it != variables_.end()) {
        return it->second;
    }
    return std::nullopt;
}

bool GameState::hasVariable(std::string_view key) const noexcept {
    return variables_.contains(std::string(key));
}




}
