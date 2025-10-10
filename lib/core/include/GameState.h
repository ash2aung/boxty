#pragma once

#include <string>
#include <vector>
#include <unordered_map>
#include <variant>
#include <functional>
#include <memory>
#include <optional>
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

struct ConstantValue {
    ConstantValueVariant data;

    template<typename Self>
    auto&& get(this Self&& self) { return std::forward<Self>(self).data; }
};

using VariableValueVariant = std::variant<
    int,
    double,
    bool,
    std::string,
    std::vector<std::shared_ptr<VariableValue>>,
    std::unordered_map<std::string, std::shared_ptr<VariableValue>>
>;

struct VariableValue {
    VariableValueVariant data;

    template<typename Self>
    auto&& get(this Self&& self) { return std::forward<Self>(self).data; }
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

private:
    // Game metadata
    std::string name_;
    std::pair<int, int> playerRange_{2, 2};
    std::pair<int, int> numRounds_{1, 10};
    bool audience_{false};
    bool publicVoting_{false};

    void initializeDefaultState() noexcept;
};

}