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

// Per-Player State
void GameState::initializePlayer(std::string_view playerName) {
    perPlayer_[std::string(playerName)] = {};
}

void GameState::removePlayer(std::string_view playerName) {
    perPlayer_.erase(std::string(playerName));
}

void GameState::setPlayerState(std::string_view playerName, std::string_view key, int value) {
    if (auto it = perPlayer_.find(std::string(playerName)); it != perPlayer_.end()) {
        it->second[std::string(key)] = value;
    }
}

std::optional<int> GameState::getPlayerState(std::string_view playerName, std::string_view key) const {
    if (auto it = perPlayer_.find(std::string(playerName)); it != perPlayer_.end()) {
        if (auto val_it = it->second.find(std::string(key)); val_it != it->second.end()) {
            return val_it->second;
        }
    }
    return std::nullopt;
}

std::vector<std::string> GameState::players() const {
    std::vector<std::string> playerNames;
    playerNames.reserve(perPlayer_.size());
    for (const auto& kv : perPlayer_) {
        playerNames.push_back(kv.first);
    }
    return playerNames;
}

std::optional<std::reference_wrapper<const std::unordered_map<std::string, int>>>
    GameState::getPlayerMap(std::string_view playerName) const {
    if (auto it = perPlayer_.find(std::string(playerName)); it != perPlayer_.end()) {
        return it->second;
    }
    return std::nullopt;
}

void GameState::clearPlayerVariable(std::string_view key) {
    for (auto& player_kv : perPlayer_) {
        player_kv.second.erase(std::string(key));
    }
}

}