#include "GameState.h"
#include "GameSpecification.h"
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
    ensureMap(variables_);
    perPlayer_     = ValueTypeWrapper(std::unordered_map<std::string, boost::recursive_wrapper<ValueTypeWrapper>>{});
    perAudience_   = ValueTypeWrapper(std::unordered_map<std::string, boost::recursive_wrapper<ValueTypeWrapper>>{});

    // Stores immutable for perplayer peraudience state
    perPlayerDefaults_   = perP;
    perAudienceDefaults_ = perA;
    initializeLocalState();
    initializeConfiguration();
}
void GameState::initializeLocalState(){
     localState = ValueTypeWrapper(
        std::unordered_map<std::string, boost::recursive_wrapper<ValueTypeWrapper>>{}
    );
}

void GameState::initializeConfiguration() {
    configuration_ = ValueTypeWrapper(
        std::unordered_map<std::string, boost::recursive_wrapper<ValueTypeWrapper>>{}
    );

    auto& configMap = getOrCreateMap(configuration_);
    for (const auto& key : spec_->setupConfigOrder) {
        const auto& variant = spec_->setupConfigs.at(key);
        std::visit([&](auto&& cfg){
            using T = std::decay_t<decltype(cfg)>;
            if constexpr (std::is_same_v<T, IntegerConfig>) {
                if (cfg.defaultValue) configMap[key] = ValueTypeWrapper(*cfg.defaultValue);
            }
            else if constexpr (std::is_same_v<T, BooleanConfig>) {
                if (cfg.defaultValue) configMap[key] = ValueTypeWrapper(*cfg.defaultValue);
            }
            else if constexpr (std::is_same_v<T, StringConfig>) {
                if (cfg.defaultValue) configMap[key] = ValueTypeWrapper(*cfg.defaultValue);
            }
            else if constexpr (std::is_same_v<T, EnumConfig>) {
                if (cfg.defaultValue) configMap[key] = ValueTypeWrapper(*cfg.defaultValue);
            }
            // JSON/QA/MC has no defaults so empty for now
            else {
                configMap[key] = ValueTypeWrapper(
                    std::unordered_map<std::string, boost::recursive_wrapper<ValueTypeWrapper>>{}
                );
            }
        }, variant);
    }
}

bool GameState::hasSpec() const noexcept {
    return spec_ != nullptr;
}

const GameSpecification& GameState::getSpec() const noexcept {
    assert(spec_ && "GameState not attached to a GameSpecification");
    return *spec_;
}

void GameState::setConfiguration(
    const std::unordered_map<std::string, ValueTypeWrapper>& configs) noexcept {

    auto& base = getOrCreateMap(configuration_);
    for (auto& [k, v] : configs) {
        if (!validateConfigType(k, v)) {
            std::cerr << std::format("Warning: invalid config type for key, ignoring\n", k);
            continue;
        }
        base[k] = v; 
    }
}

ValueTypeWrapper& GameState::getConfiguration() noexcept {
    return configuration_;
}

const ValueTypeWrapper& GameState::getConfiguration() const noexcept {
    return configuration_;
}

const ValueTypeWrapper& GameState::getConstants() const noexcept{
    return spec_->constants; 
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

bool GameState::validateConfigType(const std::string& key,const ValueTypeWrapper& value) const {
    const auto it = spec_->setupConfigs.find(key);
    if (it == spec_->setupConfigs.end()) return false;

    const ConfigVariant& variant = it->second;

    return std::visit([&](auto&& cfg) -> bool {
        using T = std::decay_t<decltype(cfg)>;

        if constexpr (std::is_same_v<T, IntegerConfig>) {
            return boost::variant2::holds_alternative<int>(value.value);
        }
        else if constexpr (std::is_same_v<T, BooleanConfig>) {
            return boost::variant2::holds_alternative<bool>(value.value);
        }
        else if constexpr (std::is_same_v<T, StringConfig>) {
            return boost::variant2::holds_alternative<std::string>(value.value);
        }
        else if constexpr (std::is_same_v<T, EnumConfig>) {
            if (!boost::variant2::holds_alternative<std::string>(value.value)) 
                return false;

            const std::string& s = boost::variant2::get<std::string>(value.value);
            return cfg.choices.contains(s);
        }
        else {
            // for JSON/QA/MC empties 
            return boost::variant2::holds_alternative<
               std::unordered_map<std::string, boost::recursive_wrapper<ValueTypeWrapper>>
            >(value.value);
        }
    }, variant);
}

// Precondition: a key of type std::string must be passed in
/* Postcondition: the value corresponding to the key, if it exists in any of
GameState's properties should be returned */
// Think of this operator overloaded method as a way to abstract over GameState as one giant hash_map;
ValueTypeWrapper& GameState::operator[](const std::string& key){
    const ValueTypeWrapper& constants = spec_->constants;

    std::vector<ValueTypeWrapper*> mutableStateProperties = {
        &localState, &variables_, &configuration_, &perPlayer_, &perAudience_
    };
    std::vector<const ValueTypeWrapper*> immutableStateProperties = {&constants};
    //first search through mutableStateProperties
    for(auto property : mutableStateProperties){
        ValueMap& map = (*property);
        auto it = map.find(key);
        if(it != map.end()){
            return (it->second.get());
        }
    }
    //if not found ^, search for the key in immutableStateProperties
    for(auto property : immutableStateProperties){
        const ValueMap& map = (*property);
        auto it = map.find(key);
        if(it != map.end()){
            return const_cast<ValueTypeWrapper&>(it->second.get());
        }
    }
    std::cout << "WE DONT HAVE IT" << std::endl;
    static ValueTypeWrapper failed;
    return failed;
}

void GameState::setValue(const std::string& key, ValueTypeWrapper& value){
    ValueMap& map = getOrCreateMap(localState);
    map[key] = value;
}

void
GameState::setPlayerMap(std::unordered_map<std::string, Player>& players) {
    players_ = &players;
}

const std::unordered_map<std::string, Player>*
GameState::getPlayerMap() const {
    return players_;
}