#include "GameState.h"
#include "GameSpecification.h"
#include <algorithm>
#include <cassert>
#include <iostream>
#include <stdexcept>

namespace {

ValueTypeWrapper emptyMap() { return ValueTypeWrapper(ValueType(ValueMap{})); }
ValueTypeWrapper emptyList() { return ValueTypeWrapper(ValueType(ValueList{})); }

ValueTypeWrapper mapOrEmpty(const ValueTypeWrapper& v) { return v.fields() ? v : emptyMap(); }

ValueTypeWrapper newPerson(const ValueTypeWrapper& defaults, const std::string& name) {
    auto fields = std::make_shared<ValueMap>(*defaults.fields());
    (*fields)["name"] = ValueTypeWrapper(name);
    return ValueTypeWrapper(ValueType(PersonRef{std::move(fields)}));
}

void removeNamed(ValueList& people, const std::string& name) {
    std::erase_if(people, [&](const auto& person) {
        return ValueTypeWrapper::toDisplay(person.get()) == name;
    });
}

} // namespace

GameState::GameState() = default;

GameState::GameState(std::shared_ptr<const GameSpecification> spec)
    : spec_(std::move(spec)) {
    assert(spec_ && "spec is null");
    initializeFromSpec();
}

void GameState::initializeFromSpec() {
    assert(spec_ && "GameState must be attached to a GameSpecification before initialization");
    // Deep copy mutables from spec. A section of the wrong type counts as empty.
    variables_ = mapOrEmpty(spec_->variables);
    perPlayerDefaults_ = mapOrEmpty(spec_->perPlayer);
    perAudienceDefaults_ = mapOrEmpty(spec_->perAudience);
    perPlayer_ = emptyMap();
    perAudience_ = emptyMap();
    players_ = emptyList();
    audience_ = emptyList();
    localState = emptyMap();
    initializeConfiguration();
}

void GameState::initializeConfiguration() {
    configuration_ = emptyMap();
    auto& configMap = getOrCreateMap(configuration_);
    for (const auto& key : spec_->setupConfigOrder) {
        std::visit([&](const auto& cfg){
            if constexpr (requires { cfg.defaultValue; }) {
                if (cfg.defaultValue) configMap[key] = ValueTypeWrapper(*cfg.defaultValue);
            } else {
                // Uploaded data has no default, so it stays empty until the owner provides it
                configMap[key] = emptyMap();
            }
        }, spec_->setupConfigs.at(key));
    }
}

bool GameState::hasSpec() const noexcept {
    return spec_ != nullptr;
}

const GameSpecification& GameState::getSpec() const noexcept {
    assert(spec_ && "GameState not attached to a GameSpecification");
    return *spec_;
}

void GameState::setConfiguration(const std::unordered_map<std::string, ValueTypeWrapper>& configs) {
    auto& base = getOrCreateMap(configuration_);
    for (auto& [k, v] : configs) {
        if (!validateConfigType(k, v)) {
            std::cerr << "Warning: ignoring the setting '" << k << "' because it has the wrong type\n";
            continue;
        }
        base[k] = v;
    }
}

ValueTypeWrapper& GameState::getConfiguration() noexcept { return configuration_; }
const ValueTypeWrapper& GameState::getConfiguration() const noexcept { return configuration_; }
const ValueTypeWrapper& GameState::getConstants() const noexcept { return spec_->constants; }
ValueTypeWrapper& GameState::getVariables() noexcept { return variables_; }
const ValueTypeWrapper& GameState::getVariables() const noexcept { return variables_; }
ValueTypeWrapper& GameState::getPerPlayer() noexcept { return perPlayer_; }
const ValueTypeWrapper& GameState::getPerPlayer() const noexcept { return perPlayer_; }
ValueTypeWrapper& GameState::getPerAudience() noexcept { return perAudience_; }
const ValueTypeWrapper& GameState::getPerAudience() const noexcept { return perAudience_; }

void GameState::addPlayer(const User& user) {
    const std::string name = user.getName();
    assert(!name.empty() && "User must have a valid name");
    if (hasPlayer(name)) return;
    const ValueTypeWrapper person = newPerson(perPlayerDefaults_, name);
    getOrCreateMap(perPlayer_)[name] = person;
    everyone_.push_back(boost::variant2::get<PersonRef>(person.value).fields);
    players_.items()->emplace_back(person);
}

void GameState::removePlayer(const std::string& playerName) {
    getOrCreateMap(perPlayer_).erase(playerName);
    removeNamed(*players_.items(), playerName);
}

void GameState::addAudience(const User& user) {
    const std::string name = user.getName();
    assert(!name.empty() && "Audience member must have a valid name");
    if (perAudience_.fields()->contains(name)) return;
    const ValueTypeWrapper person = newPerson(perAudienceDefaults_, name);
    getOrCreateMap(perAudience_)[name] = person;
    everyone_.push_back(boost::variant2::get<PersonRef>(person.value).fields);
    audience_.items()->emplace_back(person);
}

void GameState::removeAudience(const std::string& audienceName) {
    getOrCreateMap(perAudience_).erase(audienceName);
    removeNamed(*audience_.items(), audienceName);
}

void GameState::forgetPeople() {
    for (const auto& person : everyone_) {
        // Taken out first, because clearing the fields can be what deletes them
        if (const auto fields = person.lock()) const ValueMap last = std::exchange(*fields, {});
    }
    everyone_.clear();
}

bool GameState::hasPlayer(const std::string& name) const {
    return perPlayer_.fields()->contains(name);
}

bool GameState::hasPerson(const std::string& name) const {
    return hasPlayer(name) || perAudience_.fields()->contains(name);
}

ValueMap& GameState::getOrCreateMap(ValueTypeWrapper& wrapper) {
    if (auto* map = wrapper.fields()) return *map;
    wrapper.value = ValueMap{};
    return *wrapper.fields();
}

bool GameState::validateConfigType(const std::string& key,const ValueTypeWrapper& value) const {
    const auto it = spec_->setupConfigs.find(key);
    if (it == spec_->setupConfigs.end()) return false;

    return std::visit(Overload{
        [&](const IntegerConfig&) { return boost::variant2::holds_alternative<int>(value.value); },
        [&](const BooleanConfig&) { return boost::variant2::holds_alternative<bool>(value.value); },
        [&](const StringConfig&) { return boost::variant2::holds_alternative<std::string>(value.value); },
        [&](const EnumConfig& cfg) {
            auto* choice = boost::variant2::get_if<std::string>(&value.value);
            return choice && cfg.choices.contains(*choice);
        },
        [&](const QuestionAnswerConfig&) { return value.items() != nullptr; },
        [&](const MultipleChoiceConfig&) { return value.items() != nullptr; },
        [&](const JsonConfig&) { return true; }
    }, it->second);
}

ValueTypeWrapper* GameState::findChangeable(const std::string& key) {
    for (ValueTypeWrapper* section : {&localState, &variables_}) {
        if (auto it = section->fields()->find(key); it != section->fields()->end()) return &it->second.get();
    }
    if (key == "players") return &players_;
    if (key == "audience") return &audience_;
    return nullptr;
}

// Think of this operator overloaded method as a way to abstract over GameState as one giant hash_map
ValueTypeWrapper& GameState::operator[](const std::string& key){
    if (auto* found = findChangeable(key)) return *found;
    if (key == "configuration") return configuration_;
    for (const ValueTypeWrapper* section : {static_cast<const ValueTypeWrapper*>(&configuration_), &spec_->constants}) {
        const ValueMap* map = section->fields();
        if (!map) continue;
        // Reads only: anything that changes a value goes through changeable()
        if (auto it = map->find(key); it != map->end()) return const_cast<ValueTypeWrapper&>(it->second.get());
    }
    throw std::runtime_error("There is nothing named '" + key + "' in this game");
}

ValueTypeWrapper& GameState::changeable(const std::string& key) {
    if (auto* found = findChangeable(key)) return *found;
    (*this)[key]; // throws when the name doesn't exist at all
    throw std::runtime_error("'" + key + "' is a constant or a setting, so rules can't change it");
}

void GameState::setValue(const std::string& key, const ValueTypeWrapper& value){
    getOrCreateMap(localState)[key] = value;
}
