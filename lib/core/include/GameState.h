#pragma once

#include "User.h"
#include <memory>
#include <string>
#include <unordered_map>
#include "ValueType.h"
struct GameSpecification;

// Everything one running game remembers: its settings, variables, players and audience.
class GameState {
public:
    GameState();
    // shared_ptr to allow sharing GameSpecification across multiple GameState of different rooms/sessions
    explicit GameState(std::shared_ptr<const GameSpecification> spec);
    // deep copy mutable parts
    void initializeFromSpec();
    //getter for the immutable spec pointer for gameEngine use
    [[nodiscard]] const GameSpecification& getSpec() const noexcept;
    [[nodiscard]] bool hasSpec() const noexcept;
    [[nodiscard]] std::shared_ptr<const GameSpecification> getSpecPtr() const noexcept { return spec_; }
    // Called by GEM after /create is complete
    void setConfiguration(const std::unordered_map<std::string, ValueTypeWrapper>& configs);
    ValueTypeWrapper& getConfiguration() noexcept;
    const ValueTypeWrapper& getConfiguration() const noexcept;
    // runtime state to read or modify
    ValueTypeWrapper& getVariables() noexcept;
    const ValueTypeWrapper& getVariables() const noexcept;
    const ValueTypeWrapper& getConstants() const noexcept;

    // Every player and audience member by name
    ValueTypeWrapper& getPerPlayer() noexcept;
    const ValueTypeWrapper& getPerPlayer() const noexcept;
    ValueTypeWrapper& getPerAudience() noexcept;
    const ValueTypeWrapper& getPerAudience() const noexcept;
    // The same people as the lists that rules know as `players` and `audience`, in joining order
    ValueList& players() { return *players_.items(); }
    const ValueList& players() const { return *players_.items(); }
    const ValueList& audience() const { return *audience_.items(); }

    // Each new person starts with the per-player or per-audience defaults and a `name`
    void addPlayer(const User& user);
    void removePlayer(const std::string& playerName);
    void addAudience(const User& user);
    void removeAudience(const std::string& audienceName);
    // Two people whose fields point at each other would keep each other in memory. Call this when
    // the game has ended and nothing uses its people any more.
    void forgetPeople();
    bool isListOfPeople(const ValueTypeWrapper& value) const { return &value == &players_ || &value == &audience_; }
    bool hasPlayer(const std::string& name) const;
    bool hasPerson(const std::string& name) const;

    // public for testing
    static ValueMap& getOrCreateMap(ValueTypeWrapper& wrapper);
    bool validateConfigType(const std::string& key,const ValueTypeWrapper& value) const;

    // Looks a top-level name up in the state. Throws std::runtime_error if there is no such name.
    ValueTypeWrapper& operator[](const std::string& key);
    // The same, for a rule that is about to change the value: constants and settings are read-only.
    ValueTypeWrapper& changeable(const std::string& key);
    void setValue(const std::string& key, const ValueTypeWrapper& value);

private:
    ValueTypeWrapper* findChangeable(const std::string& key);
    void initializeConfiguration();

    std::shared_ptr<const GameSpecification> spec_;
    ValueTypeWrapper configuration_;
    ValueTypeWrapper variables_;
    ValueTypeWrapper perPlayer_;
    ValueTypeWrapper perAudience_;
    ValueTypeWrapper players_;
    ValueTypeWrapper audience_;
    ValueTypeWrapper localState;
    std::vector<std::weak_ptr<ValueMap>> everyone_; // also those who left
    // Default values defined by the game spec, read only
    ValueTypeWrapper perPlayerDefaults_;
    ValueTypeWrapper perAudienceDefaults_;
};
