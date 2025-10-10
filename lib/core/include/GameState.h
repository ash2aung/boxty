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

}