#pragma once
#include <string>
#include <vector>
#include <unordered_map>
#include <unordered_set>
#include <optional>
#include <memory>
#include <utility>
#include "TreeInterpreter.h"
#include "GameState.h"

struct GameOutput {
    std::vector<std::string> publicLines; // Send to session
    std::unordered_map<std::string, std::vector<std::string>> privateLines;
    //TODO lines for only players -> no spectators
};

class GameEngine {
    using GatheredConfigs = std::unordered_map<std::string, ValueTypeWrapper>;
    using GameRules = std::vector<RuleStructure>;
public:

    explicit GameEngine(GameState state, int maxRounds, GatheredConfigs configs);
    void setUpRules(GameRules);
    void executeRules(std::vector<RuleStructure> rules);
    void executeRules(std::vector<RuleStructure> rules, GameOutput& out);
    void buildFromGameState(GameState& state);
    //sets up configuration in GameState
    void setUpConfigs(GatheredConfigs gatheredConfigs);
    void start(GameOutput& out);
    bool isGameOver() const;
    bool hasGameStarted() const {    return gameStarted_;    }

    void addPlayer(const std::string& name, GameOutput& out);
    void removePlayer(const std::string& name, GameOutput& out);
    void applyMove(const std::string& name, const std::string& move, GameOutput& out);
    void timer(GameOutput& out);

    int getCurrentRound() const {    return currentRound_;    }

    const std::unordered_map<std::string, Player>& getPlayers() const { return players_; }

    std::vector<std::string> getAvailableMoves() const {    return options_;    }

    std::string toString() const;

    GatheredConfigs getInitialConfigs() const;
    std::shared_ptr<const GameSpecification> getSpecification() const;

    static bool tryGetString(const ValueTypeWrapper& v, std::string& out);
    static bool tryIndex(const ValueTypeWrapper& v, size_t i, ValueTypeWrapper& out);
    static bool tryField(const ValueTypeWrapper& v, const std::string& key, ValueTypeWrapper& out);
private:
    GameState gameState; 
        // Must come before maxRounds_ to match the constructor argList to resolve warnings
    
    int maxRounds_ = 1;
    std::string roundsPrompt_;
    std::vector<std::string> options_;
    std::unordered_map<std::string, std::string> beats_;
    bool hasBeats_ = false;

    int currentRound_ = 0;
    std::unordered_map<std::string, Player> players_;
    std::vector<std::string> winners_;
    GameRules gameRules;

private:
    void buildFromSpec(const GameSpecification& spec, int maxRounds);
    void emitRoundPrompt(GameOutput& out);
    void tallyRound(GameOutput& out);
    void clearChoices();
    void loadOptionsFromConstants(const ValueTypeWrapper& constants);
    void updateScoresFromWinners();

    bool gameStarted_ = false;

    GatheredConfigs initialConfigs_;
};
