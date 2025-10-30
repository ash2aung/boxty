#pragma once

#include "Server.h"
#include "Lobby.h"
#include "GameEngineManager.h"
#include "GameEngine.h"
#include "CommandRouter.h"

#include <deque>
#include <string>
#include <vector>
#include <unordered_map>

// Forward Declarations
class Lobby;
class GameEngineManager;

class IOManager {
public:
    // Message channel enum
    // [SERVER] will be connect, disconnect, shutdown ("Welcome!", "Server is shutting down in 2 minutes...")
    // [LOBBY] will be lobby related (\help, \name) and pre-GameEngine stuff (\create, \list)
    // [SESSION] will be related to the individual game sessions ("Alice has joined the session!", "Bob has left the session!")
    // [GAME] will be for game play ("Choose your weapon!")
    enum class Channel {    Server, Lobby, Session, Game, Debug    };

    IOManager();

    // ------------------------------------------------------------------------
    // Connection Lifecycle
    // ------------------------------------------------------------------------

    void onConnect(networking::Connection c);
    void onDisconnect(networking::Connection c);
    void onMessage(networking::Connection c, const std::string& text);

    // ------------------------------------------------------------------------
    // Core Outbound Queue
    // ------------------------------------------------------------------------

    void addPendingMessage(networking::Connection c, const std::string& text);
    void exportPendingMessages(std::deque<networking::Message>& out);

    // ------------------------------------------------------------------------
    // Unified Message Interface
    // ------------------------------------------------------------------------

    void send(Channel channel, networking::Connection c, const std::string& text);
    void broadcast(Channel channel, const std::string& text);
    void sendGroup(Channel channel, const std::vector<networking::Connection>& group, const std::string& text);

    // ------------------------------------------------------------------------
    // Convenience Wrappers (for semantic readability)
    // ------------------------------------------------------------------------

    inline void sendServerMessage(networking::Connection c, const std::string& text)
        { send(Channel::Server, c, text); }
    inline void broadcastServerMessage(const std::string& text)
        { broadcast(Channel::Server, text); }

    inline void sendLobbyMessage(networking::Connection c, const std::string& text)
        { send(Channel::Lobby, c, text); }
    inline void broadcastLobbyMessage(const std::string& text)
        { broadcast(Channel::Lobby, text); }

    inline void sendSessionMessage(networking::Connection c, const std::string& text)
        { send(Channel::Session, c, text); }
    inline void broadcastSessionMessage(const std::string& text)
        { broadcast(Channel::Session, text); }

    inline void sendGameMessage(networking::Connection c, const std::string& text)
        { send(Channel::Game, c, text); }
    inline void broadcastGameMessage(const std::string& text)
        { broadcast(Channel::Game, text); }

    // ------------------------------------------------------------------------
    // Utility
    // ------------------------------------------------------------------------
    void queueMessage(networking::Connection c, Channel channel, const std::string& text);

    // ------------------------------------------------------------------------
    // Routing
    // ------------------------------------------------------------------------
    Lobby& getLobby() {     return lobby_;    }
    GameEngineManager& getGameEngineManager() {    return gem_;    }

private:
    // ------------------------------------------------------------------------
    // Internal helpers
    // ------------------------------------------------------------------------
    std::string prefix(Channel channel) const;

    // ------------------------------------------------------------------------
    // Subsystems
    // ------------------------------------------------------------------------
    Lobby lobby_;
    GameEngineManager gem_;
    CommandRouter router_;

    // ------------------------------------------------------------------------
    // Outgoing buffer for all messages to be sent by the server
    // ------------------------------------------------------------------------
    std::deque<networking::Message> pending_;
};