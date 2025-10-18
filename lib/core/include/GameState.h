#pragma once

#include <string>
#include <vector>
#include <unordered_map>
#include <variant>
#include <functional>
#include <memory>
#include <optional>
#include <utility>
#include <expected>
#include <format>

namespace game {

struct GameStateResponse {
    bool success = true;
    std::string message;
    std::vector<std::string> events; //  round_start, winner_determined
    std::unordered_map<std::string, std::string> metadata;
    
    static GameStateResponse ok(std::string_view msg = "") {
        return GameStateResponse{.success = true, .message = std::string(msg)};
    }
    
    static GameStateResponse error(std::string_view msg) {
        return GameStateResponse{.success = false, .message = std::string(msg)};
    }
    
    static GameStateResponse withEvent(std::string_view event, std::string_view msg = "") {
        GameStateResponse r{.success = true, .message = std::string(msg)};
        r.events.emplace_back(event);
        return r;
    }
};

struct ConstantValue;
struct VariableValue;

using ConstantValueVariant = std::variant<
    int,
    double,
    bool,
    std::string,
    std::vector<std::shared_ptr<ConstantValue>>,
    std::unordered_map<std::string, std::shared_ptr<ConstantValue>>
>;


using VariableValueVariant = std::variant<
    int,
    double,
    bool,
    std::string,
    std::vector<std::shared_ptr<VariableValue>>,
    std::unordered_map<std::string, std::shared_ptr<VariableValue>>
>;

struct ConstantValue
{
    ConstantValueVariant data;

    constexpr decltype(auto) get() & noexcept        { return (data); }
    constexpr decltype(auto) get() const & noexcept  { return (data); }
    constexpr decltype(auto) get() && noexcept       { return std::move(data); }
    constexpr decltype(auto) get() const && noexcept { return std::move(data); }
};

struct VariableValue
{
    VariableValueVariant data;

    constexpr decltype(auto) get() & noexcept        { return (data); }
    constexpr decltype(auto) get() const & noexcept  { return (data); }
    constexpr decltype(auto) get() && noexcept       { return std::move(data); }
    constexpr decltype(auto) get() const && noexcept { return std::move(data); }
};

class GameState {
public:
    GameState() = default;
    explicit GameState(std::string_view gameName);

    // Rule of zero
    GameState(const GameState&) = default;
    GameState(GameState&&) noexcept = default;
    GameState& operator=(const GameState&) = default;
    GameState& operator=(GameState&&) noexcept = default;
    ~GameState() = default;

    // Game Configuration
    [[nodiscard]] std::string_view name() const noexcept { return name_; }
    void setName(std::string_view name) { name_ = name; }

    [[nodiscard]] std::pair<int, int> playerRange() const noexcept { return playerRange_; }
    void setPlayerRange(int min, int max) noexcept { playerRange_ = {min, max}; }

    [[nodiscard]] std::pair<int, int> roundRange() const noexcept { return numRounds_; }
    void setRoundRange(int min, int max) noexcept { numRounds_ = {min, max}; }

    [[nodiscard]] bool hasAudience() const noexcept { return audience_; }
    void setAudience(bool enabled) noexcept { audience_ = enabled; }

    [[nodiscard]] bool isPublicVoting() const noexcept { return publicVoting_; }
    void setPublicVoting(bool enabled) noexcept { publicVoting_ = enabled; }

    // Constants Management
    void setConstant(std::string_view key, const ConstantValue& value);
    void setConstant(std::string_view key, ConstantValue&& value);

    [[nodiscard]] std::optional<ConstantValue> getConstant(std::string_view key) const;
    [[nodiscard]] bool hasConstant(std::string_view key) const noexcept;
    [[nodiscard]] const auto& constants() const noexcept { return constants_; }

    // Variables Management
    void setVariable(std::string_view key, const VariableValue& value);
    void setVariable(std::string_view key, VariableValue&& value);

    [[nodiscard]] std::optional<VariableValue> getVariable(std::string_view key) const;
    [[nodiscard]] bool hasVariable(std::string_view key) const noexcept;
    [[nodiscard]] const auto& variables() const noexcept { return variables_; }
    
    // Per-Player State 
    void initializePlayer(std::string_view playerName);
    void removePlayer(std::string_view playerName);
    void setPlayerState(std::string_view playerName, std::string_view key, int value);
    
    [[nodiscard]] std::optional<int> getPlayerState(
        std::string_view playerName, 
        std::string_view key) const;
    
    [[nodiscard]] std::vector<std::string> players() const;
    [[nodiscard]] size_t playerCount() const noexcept { return perPlayer_.size(); }
    
    [[nodiscard]] std::optional<std::reference_wrapper<const std::unordered_map<std::string, int>>> 
        getPlayerMap(std::string_view playerName) const;

    void clearPlayerVariable(std::string_view key);

    // Rule Enforcement
    void registerRule(std::string_view ruleName,
                     std::function<GameStateResponse(GameState&)> ruleFunc);

    [[nodiscard]] GameStateResponse enforceRule(std::string_view ruleName);

    [[nodiscard]] bool hasRule(std::string_view ruleName) const noexcept;
    [[nodiscard]] std::vector<std::string> ruleNames() const;

    // Round Management 
    [[nodiscard]] int currentRound() const noexcept { return currentRound_; }
    void setCurrentRound(int round) noexcept { currentRound_ = round; }
    void incrementRound() noexcept { ++currentRound_; }
    
    [[nodiscard]] int totalRounds() const noexcept { return totalRounds_; }
    void setTotalRounds(int rounds) noexcept { totalRounds_ = rounds; }
    
    [[nodiscard]] bool isGameOver() const noexcept { return currentRound_ >= totalRounds_; }
    
    // Utility Methods 
    void reset() noexcept;
    [[nodiscard]] std::string toString() const; 

private:
    // Game metadata
    std::string name_;
    std::pair<int, int> playerRange_{2, 2};
    std::pair<int, int> numRounds_{1, 10};
    bool audience_{false};
    bool publicVoting_{false};

     // Game data
    std::unordered_map<std::string, ConstantValue> constants_;
    std::unordered_map<std::string, VariableValue> variables_;
    std::unordered_map<std::string, std::unordered_map<std::string, int>> perPlayer_;

    // Rule enforcement
    std::unordered_map<std::string, std::function<GameStateResponse(GameState&)>> enforceRules_;

    void initializeDefaultState() noexcept;

    // to track rounds
    int currentRound_{0};
    int totalRounds_{1};
};

// Helper Functions for Rock Paper Scissors 
namespace rps {
    struct Weapon {
        std::string name;
        std::string beats;
    };
    
    [[nodiscard]] GameState createRPSGameState(int numRounds = 3);

    void registerRPSRules(GameState& state);

    GameStateResponse checkWinner(GameState& state);
    GameStateResponse tallyScores(GameState& state);
    GameStateResponse displayScores(GameState& state);

    [[nodiscard]] std::vector<Weapon> getWeapons();
}

}