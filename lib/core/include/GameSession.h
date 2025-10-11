#pragma once

#include "../../adapters/include/Server.h"
#include "RoomVisibility.h"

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

    GameSession() = default;

    // Creates a session with the specified `code` and `owner`;
    // at the same time, automatically adds the `owner` to the player set (players_) to ensure the owner is inside the room (Owner are also player).
    GameSession(std::string code, Connection owner)
      : code_(std::move(code)), owner_(owner) {
        players_.insert(owner_);
    }

    GameSession(std::string code, Connection owner, RoomVisibility visibility);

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

    std::size_t playersCount()   const { return players_.size(); } // Gets the number of players.
    std::size_t audiencesCount() const { return audiences_.size(); } // Gets the number of audiences.

    void setVisibility(RoomVisibility v); // Sets the session's visibility (public/private)
    RoomVisibility visibility() const; // Gets the session's visibility (public/private)
    // TODO: The above two methods are temporary and should be moved to their GameEngine couterpart

private:
    std::string code_; // The session's invite code / ID (Currently are same)
    Connection owner_{}; // The connection of the session owner.
    std::unordered_set<Connection, networking::ConnectionHash> players_; // set of players
    std::unordered_set<Connection, networking::ConnectionHash> audiences_; // set of audiences
    RoomVisibility visibility_;
    // TODO: Same here, move to GameEngine
};