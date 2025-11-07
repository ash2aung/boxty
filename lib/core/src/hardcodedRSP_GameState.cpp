#include "hardcodedRSP_GameState.h"
#include "GameEngine.h"
#include <sstream>

namespace game {

GameState::GameState(std::string_view gameName)
    : name_(gameName) {
    initializeDefaultState();
}

void GameState::initializeDefaultState() noexcept {
    constants_.clear();
    variables_.clear();
    perPlayer_.clear();
    enforceRules_.clear();
    currentRound_ = 0;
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

// Rule Enforcement
void GameState::registerRule(std::string_view ruleName,
                     std::function<GameStateResponse(GameState&)> ruleFunc) {
    enforceRules_[std::string(ruleName)] = std::move(ruleFunc);
}

GameStateResponse GameState::enforceRule(std::string_view ruleName) {
    if (auto it = enforceRules_.find(std::string(ruleName)); it != enforceRules_.end()) {
        return it->second(*this);
    }
    return GameStateResponse::error(std::format("Rule '{}' not found.", ruleName));
}

bool GameState::hasRule(std::string_view ruleName) const noexcept {
    return enforceRules_.contains(std::string(ruleName));
}

std::vector<std::string> GameState::ruleNames() const {
    std::vector<std::string> names;
    names.reserve(enforceRules_.size());
    for (const auto& kv : enforceRules_) {
        names.push_back(kv.first);
    }
    return names;
}

// Utility Methods
void GameState::reset() noexcept {
    initializeDefaultState();
}

std::string GameState::toString() const {
    std::stringstream ss;
    ss << "Game: " << name_ << ", Round: " << currentRound_ << "/" << totalRounds_ << "\n";
    ss << "Players: " << playerCount() << "\n";
    for (const auto& player_name : players()) {
        ss << "  - " << player_name;
        if (auto map_ref = getPlayerMap(player_name)) {
            const auto& map = map_ref->get();
            if (auto it = map.find("score"); it != map.end()) {
                ss << " (Score: " << it->second << ")";
            }
        }
        ss << "\n";
    }
    return ss.str();
}

// rps helpers
namespace rps {

    GameState createRPSGameState(int numRounds) {
        GameState state("RockPaperScissors");
        state.setTotalRounds(numRounds);
        state.setPlayerRange(2, 2);
        return state;
    }

    void registerRPSRules(GameState& state) {
        state.registerRule("tallyScores", tallyScores);
        state.registerRule("checkWinner", checkWinner);
    }

    GameStateResponse tallyScores(GameState& state) {
        auto players = state.players();
        if (players.size() != 2) {
            return GameStateResponse::error("Tallying scores requires exactly 2 players.");
        }

        auto p1_name = players[0];
        auto p2_name = players[1];

        auto p1_choice_opt = state.getPlayerState(p1_name, "choice");
        auto p2_choice_opt = state.getPlayerState(p2_name, "choice");

        if (!p1_choice_opt || !p2_choice_opt) {
            return GameStateResponse::error("One or more players have not made a choice.");
        }

        int p1_choice = *p1_choice_opt;
        int p2_choice = *p2_choice_opt;

        // 0: rock, 1: paper, 2: scissors
        if (p1_choice == p2_choice) {
            return GameStateResponse::ok("It's a tie!");
        }

        std::string winner;
        if ((p1_choice == 0 && p2_choice == 2) ||
            (p1_choice == 1 && p2_choice == 0) ||
            (p1_choice == 2 && p2_choice == 1)) {
            winner = p1_name;
        } else {
            winner = p2_name;
        }
        
        auto score_opt = state.getPlayerState(winner, "score");
        int current_score = score_opt.value_or(0);
        state.setPlayerState(winner, "score", current_score + 1);

        return GameStateResponse::ok(winner + " wins the round!");
    }

    GameStateResponse checkWinner(GameState& state) {
        if (!state.isGameOver()) {
            return GameStateResponse::ok("Game is not over yet.");
        }

        auto players = state.players();
        if (players.size() != 2) {
            return GameStateResponse::error("Cannot determine winner without 2 players.");
        }

        auto p1_name = players[0];
        auto p2_name = players[1];

        int p1_score = state.getPlayerState(p1_name, "score").value_or(0);
        int p2_score = state.getPlayerState(p2_name, "score").value_or(0);

        std::string message;
        if (p1_score == p2_score) {
            message = "The game is a draw!";
        } else if (p1_score > p2_score) {
            message = "The winner is " + p1_name + "!";
        } else {
            message = "The winner is " + p2_name + "!";
        }
        
        auto response = GameStateResponse::withEvent("winner_determined", message);
        response.metadata["winner"] = (p1_score > p2_score) ? p1_name : p2_name;
        if (p1_score == p2_score) response.metadata["winner"] = "draw";
        
        return response;
    }

    std::vector<Weapon> getWeapons() {
        return {{"Rock", "Scissors"}, {"Paper", "Rock"}, {"Scissors", "Paper"}};
    }

} // namespace rps
} // namespace game
