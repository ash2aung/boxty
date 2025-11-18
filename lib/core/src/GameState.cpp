#include "GameState.h"
#include <sstream>
#include <cassert>
#include <iostream>

GameState::GameState() = default;

GameState::GameState(std::shared_ptr<const GameSpecification> spec)
    : spec_(std::move(spec)) {
    assert(spec_ && "spec is null");
    initializeFromSpec();
}

void GameState::initializeFromSpec() {
    assert(spec_ && "GameState must be attached to a GameSpecification before initialization");
    // this is for the case when spec has empty vars, perPlayer, perAudience
    auto ensureMap = [](ValueTypeWrapper& v){
        using Map = std::unordered_map<std::string, boost::recursive_wrapper<ValueTypeWrapper>>;
        if (!boost::variant2::holds_alternative<Map>(v.value)) {
            v.value = Map{};
        }
    };
    ValueTypeWrapper vars = spec_->variables;
    ValueTypeWrapper perP = spec_->perPlayer;
    ValueTypeWrapper perA = spec_->perAudience;

    ensureMap(vars);
    ensureMap(perP);
    ensureMap(perA);

    // Deep copy mutables from spec
    variables_     = vars;
    perPlayer_     = ValueTypeWrapper(std::unordered_map<std::string, boost::recursive_wrapper<ValueTypeWrapper>>{});
    perAudience_   = ValueTypeWrapper(std::unordered_map<std::string, boost::recursive_wrapper<ValueTypeWrapper>>{});

    // Stores immutable for perplayer peraudience state
    perPlayerDefaults_   = perP;
    perAudienceDefaults_ = perA;
}

bool GameState::hasSpec() const noexcept {
    return spec_ != nullptr;
}

const GameSpecification& GameState::getSpec() const noexcept {
    assert(spec_ && "GameState not attached to a GameSpecification");
    return *spec_;
}

void GameState::addPlayer(const User& user) {
    assert(!user.getName().empty() && "User must have a valid name");
    auto& playerMap = getOrCreateMap(perPlayer_);
    playerMap[user.getName()] = perPlayerDefaults_;
}

void GameState::removePlayer(const std::string& playerName) {
    auto& playerMap = getOrCreateMap(perPlayer_);
    playerMap.erase(playerName);
}

void GameState::addAudience(const User& user) {
    assert(!user.getName().empty() && "Audience member must have a valid name");
    auto& audienceMap = getOrCreateMap(perAudience_);
    audienceMap[user.getName()] = perAudienceDefaults_;
}

void GameState::removeAudience(const std::string& audienceName) {
    auto& audienceMap = getOrCreateMap(perAudience_);
    audienceMap.erase(audienceName);
}

std::unordered_map<std::string, boost::recursive_wrapper<ValueTypeWrapper>>&
GameState::getOrCreateMap(ValueTypeWrapper& wrapper) {
    using MapType = std::unordered_map<std::string, boost::recursive_wrapper<ValueTypeWrapper>>;
    if (auto* map = boost::variant2::get_if<MapType>(&wrapper.value)) {
        return *map;
    }
    wrapper.value = MapType{};
    return *boost::variant2::get_if<MapType>(&wrapper.value);
}

ValueTypeWrapper& GameState::getVariables() noexcept { 
    return variables_; 
}

const ValueTypeWrapper& GameState::getVariables() const noexcept { 
    return variables_; 
}

ValueTypeWrapper& GameState::getPerPlayer() noexcept { 
    return perPlayer_; 
}

const ValueTypeWrapper& GameState::getPerPlayer() const noexcept { 
    return perPlayer_; 
}

ValueTypeWrapper& GameState::getPerAudience() noexcept { 
    return perAudience_; 
}

const ValueTypeWrapper& GameState::getPerAudience() const noexcept { 
    return perAudience_; 
}

