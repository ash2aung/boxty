#pragma once

#include "Server.h"
#include "GameEngineManager.h"
#include "User.h"

#include <deque>
#include <optional>
#include <string>
#include <unordered_map>
#include <unordered_set>

class CommandRouter;
class WebCommands;

// Knows everybody who is connected. It gives people their names, runs the lobby chat, and passes
// everything else on: text commands to the CommandRouter and JSON to WebCommands.
class Lobby {
public:

    // -----------------------------------------------------------------------------
    //  Lifecycle
    // -----------------------------------------------------------------------------

    void onConnect(networking::Connection c);
    void onDisconnect(networking::Connection c);
    void onMessage(networking::Connection c, const std::string& text);

	// Moves all pending messages to the server outbox
    void exportPendingMessages(std::deque<networking::Message>& outbox);

    // -----------------------------------------------------------------------------
    //  User queries
    // -----------------------------------------------------------------------------

    std::optional<std::string> getName(networking::Connection c) const;
    bool isUnregistered(networking::Connection c) const { return unregisteredConnections_.contains(c); }
    bool isRenaming(networking::Connection c) const { return renaming_.contains(c); }
    bool isWebClient(networking::Connection c) const { return web_.contains(c); }
    std::string getOnlineUsersList() const;

    // -----------------------------------------------------------------------------
    //  Commands
    // -----------------------------------------------------------------------------

    void executeCmdHelp(networking::Connection c);
    // Names or renames someone. Without a name, the next thing they type is taken as the name.
    void executeCmdName(networking::Connection c, const std::string& nameCandidate);
    void executeCmdWho(networking::Connection c);
    void executeCmdLobbyChat(networking::Connection c, const std::string& text);

    // Gives a connection this name. Returns what was wrong with it, or nothing.
    std::optional<std::string> requestName(networking::Connection c, const std::string& name);
    // Gives a name back to someone who has reconnected, even if their old connection still has it
    void restoreName(networking::Connection c, const std::string& name);

    // -----------------------------------------------------------------------------
    //  Wiring
    // -----------------------------------------------------------------------------

    void setGameEngineManager(GameEngineManager* gem) { gem_ = gem; }
    void setCommandRouter(CommandRouter* router) { router_ = router; }
    void setWebCommands(WebCommands* web) { webCommands_ = web; }

    void addPendingMessage(networking::Connection c, const std::string& text);

private:
	// Lets the GameEngineManager send messages and look up names
    void bindGemCallbacks();

    std::optional<std::string> validateNameRequest(networking::Connection c, const std::string& name) const;
    bool isNameTaken(networking::Connection c, const std::string& name) const;
    void broadcastMessage(const std::string& text);

	// Everyone who has picked a name
    std::unordered_map<networking::Connection, User, networking::ConnectionHash> registeredConnections_;

	// Everyone who has not. They can't use commands or chat yet.
    std::unordered_set<networking::Connection, networking::ConnectionHash> unregisteredConnections_;

    std::unordered_set<networking::Connection, networking::ConnectionHash> renaming_;

	// Connections that speak JSON instead of text
    std::unordered_set<networking::Connection, networking::ConnectionHash> web_;

	// Outgoing messages, until the server collects them
    std::deque<networking::Message> pending_;

    GameEngineManager* gem_ = nullptr;
    CommandRouter* router_ = nullptr;
    WebCommands* webCommands_ = nullptr;
};
