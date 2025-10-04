#pragma once

#include <iostream>
#include <string>
#include <vector>
#include <optional>
#include <string_view>

// ------------------------
// Faked Data (for now)
// ------------------------

struct Player {
    std::string name;
    std::string id;

    Player(std::string n, std::string i);
};

enum class GameState {
    WAITING,
    RUNNING,
    ENDED
};

struct GameSpec {
    std::string name = "FakedGame";
    int maxPlayers = 4;
};

enum class SessionResult {  // straightforward but for clarity:
    SUCCESS,                // operation succeeded
    ALREADY_HAS_HOST,       // tried to assign host but one already exists
    NO_HOST_ASSIGNED,       // tried to start but no host set so couldn't start
    SESSION_FULL,           // cannot add player, session full
    PLAYER_EXISTS,          // tried to add a player who is already added to session
    PLAYER_NOT_FOUND,       // tried to remove someone not in session
    ALREADY_RUNNING,        // tried to start an already running session
    ALREADY_ENDED,          // tried to end an already ended session
    INVALID_OPERATION       // generic fallback
};

// ------------------------
// GameSession Declaration
// ------------------------

class GameSession {
private:
    std::string sessionId;
    std::vector<Player> players;
    GameState state{GameState::WAITING};
    GameSpec spec;
    std::optional<std::string> sessionHostId;
    std::string inviteCode{"FAKE1234"};

public:
    GameSession(std::string id, GameSpec s);

    bool assignHost(const Player& p);
    bool addPlayer(const Player& p);
    bool removePlayer(std::string_view name);
    bool startSession();
    bool endSession();

    std::string_view getInviteCode() const noexcept;
    void handleCommand(std::string_view cmd);

    // Expose internal state for testing (read-only)
    GameState getState() const { return state; }
    const std::vector<Player>& getPlayers() const { return players; }
    std::optional<std::string> getHostId() const { return sessionHostId; }
};