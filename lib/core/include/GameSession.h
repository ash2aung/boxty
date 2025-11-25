#pragma once

#include "Server.h"
#include "GameState.h"

#include <unordered_set>
#include <unordered_map>
#include <string>
#include <deque>
#include <vector>

#include <optional>
#include <functional>

namespace networking { struct Message; }



// Each room is identified by a unique code_ (currently also used as the invite code).
// There are three roles: owner, player, and audience.
// owner_ is the creator/owner of the room (has privileges such as starting or closing the session).
// players_ stores the connections of "players"; audiences_ stores the connections of "audiences".
// This class currently only provides query and modification interfaces for GameSessionManager / Lobby. You can consider this as a API (or internal class interface).

// Originally, GameSession and GameSessionManager were two classes in the same .cpp file.
// Based on the design, I split them into separate files. However, I found that most of the concrete logic is still handled by GameSessionManager.
// ---
// I'm also still unsure how to implement the game configuration, so the limitation of player count and number of rounds are still placeholders. 
// According to the intended flow, when a user creates a room they must configure it first, and only then can other users join. 
// For example, the user might set a maximum of 3 players and 5 rounds; then the session is created, and those limits should be enforced. 
// Again I'm not yet clear on how to implement this configuration in practice.


class GameSession {
public:
    using Connection = networking::Connection;

    void setAudienceAllowed(bool allowed) { audienceAllowed_ = allowed; }
    bool audienceAllowed() const { return audienceAllowed_; }
    std::vector<Connection> getAudience() const {    return std::vector<Connection>(audiences_.begin(), audiences_.end());    }



    GameSession() = default;

    // Creates a session with the specified `code` and `owner`;
    // at the same time, automatically adds the `owner` to the player set (players_) to ensure the owner is inside the room (Owner are also player).
    GameSession(std::string code,
        Connection owner, 
        std::shared_ptr<const GameSpecification> spec,
        //int minPlayers,
        int maxPlayers, 
        int maxRounds, 
        bool roomVisibility);

    const std::string& code() const { return code_; } // Retrieves the session's invite code / ID (Currently are same).
    Connection owner() const { return owner_; } // Retrieves the session owner's connection.

    bool has(Connection c) const { // Checks whether a given connection(user) is in this session
        return players_.count(c) || audiences_.count(c);
    }

    void addPlayer(Connection c) { players_.insert(c); } // Adds a connection(user) to the "player" set
    void addAudience(Connection c) { audiences_.insert(c); } // Adds a connection(user) to the "audience" set
    void remove(Connection c) { // Removes a connection(user) from the session
        players_.erase(c);
        audiences_.erase(c);
    }
    
    // Checks whether the session is empty
    bool empty() const {
        return players_.empty() && audiences_.empty();
    }

	bool isPlayer(Connection c) const {
    	return players_.count(c) > 0;
	}

    std::size_t playersCount()   const { return players_.size(); } // Gets the number of players.
    std::size_t audiencesCount() const { return audiences_.size(); } // Gets the number of audiences.

    GameState& gameState() { return gameState_; }
    const GameState& gameState() const { return gameState_; }

    void setRoomVisibility(bool v);
    bool getRoomVisibility() const;

    //int minPlayers() const { return minPlayers_; }
    int maxPlayers() const { return maxPlayers_; }
    int maxRounds() const { return maxRounds_; }

    std::vector<Connection> getPlayerConnections() const {
        return std::vector<Connection>(players_.begin(), players_.end());
    }

    const GameSpecification& spec() const {    return *spec_;    }

private:
    std::string code_; // The session's invite code / ID (Currently are same)
    Connection owner_{}; // The connection of the session owner.
    std::unordered_set<Connection, networking::ConnectionHash> players_; // set of players
    std::unordered_set<Connection, networking::ConnectionHash> audiences_; // set of audiences
    std::shared_ptr<const GameSpecification> spec_; // immutable 
    GameState gameState_;
    //int minPlayers_ = 0;
    int maxPlayers_ = 0;
    int maxRounds_ = 0;
    bool audienceAllowed_ = true;
    bool roomVisibility_ = true;
};
