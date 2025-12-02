#pragma once

#include "User.h"
#include <memory>
#include <string>
#include <unordered_map>
#include <optional>
#include <cassert>
#include <format>
#include "ValueType.h"
#include "Player.hpp"
class GameSpecification;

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
    // Called by GEM after /create is complete
    void setConfiguration(const std::unordered_map<std::string, ValueTypeWrapper>& configs) noexcept;
    // Access for engine 
    ValueTypeWrapper& getConfiguration() noexcept;
    const ValueTypeWrapper& getConfiguration() const noexcept;
    // runtime state to read or modify
    ValueTypeWrapper& getVariables() noexcept; 

    const ValueTypeWrapper& getConstants() const noexcept;
    // read only when we don't want anyone to accidently modify it
    const ValueTypeWrapper& getVariables() const noexcept; 
    ValueTypeWrapper& getPerPlayer() noexcept; 
    const ValueTypeWrapper& getPerPlayer() const noexcept; 
    ValueTypeWrapper& getPerAudience() noexcept; 
    const ValueTypeWrapper& getPerAudience() const noexcept; 
    // add player to per-player{} 
    void addPlayer(const User& user);
    // remove player from per-player{} and clean up data connected to them
    void removePlayer(const std::string& playerName);
    void addAudience(const User& user);
    void removeAudience(const std::string& audienceName);
    [[nodiscard]] std::string toString() const;
    // public for testing
    static std::unordered_map<std::string, boost::recursive_wrapper<ValueTypeWrapper>>&
        getOrCreateMap(ValueTypeWrapper& wrapper);
    bool validateConfigType(const std::string& key,const ValueTypeWrapper& value) const;
    void initializeLocalState();
    ValueTypeWrapper& operator[](const std::string& key);
    void setValue(const std::string& key, ValueTypeWrapper& value);
    [[nodiscard]] std::shared_ptr<const GameSpecification> getSpecPtr() const noexcept {
        return spec_;
    }

    
    void
    setPlayerMap(std::unordered_map<std::string, Player>& players);
    
    const std::unordered_map<std::string, Player>*
    getPlayerMap() const;

private:
    std::shared_ptr<const GameSpecification> spec_; 
    ValueTypeWrapper configuration_;
    ValueTypeWrapper variables_;   
    ValueTypeWrapper perPlayer_;   
    ValueTypeWrapper perAudience_; 
    ValueTypeWrapper localState; 
    // Default values defined by the game spec, read only 
    ValueTypeWrapper perPlayerDefaults_;
    ValueTypeWrapper perAudienceDefaults_;
    std::unordered_map<std::string, Player>* players_;
    void initializeConfiguration();
};
