#pragma once

#include "Server.h"
#include "GameSession.h"
//#include "IOManager.h" // will include when implementing IOManager
#include <unordered_set>
#include <unordered_map>
#include <string>
#include <deque>
#include <vector>
#include <optional>
#include <functional>
#include <cstdlib>
#include "User.h"
#include "GameSpecification.h"

//class IOManager; // forward declaration

class GameEngine;

namespace networking { struct Message; }

// Responsible for managing the lifecycle and routing of all game sessions (GameSession):
// 1. Create rooms (via command /create -> select type / player count / rounds)
// 2. Join, leave, or close rooms (/join, /leave, /close)
// 3. Handle in-session broadcasts, lobby broadcasts, and mute control (/mute on|off)
// 4. Manage mappings between connections and their sessions, creation states, and mute states
//
// This class does not send network messages to server directly; instead, it delegates all sending through callbacks handled by the Lobby:
//   addPendingMessage(c, text)  -> send a private message or prompt to a specific connection
//   broadcastToLobby(text)      -> broadcast a message to the lobby
//   getUserName(c)              -> query the username associated with a connection

class GameEngineManager {
public:

// IO Structs
struct ExitResult {
    bool wasInSession = false;
    bool wasOwnerOfSession = false;
    bool sessionClosed = false;

    std::string code;
    std::string leaveCaller; // User who used /leave command

    std::vector<std::string> removedPlayers;     // players disconnected because session closed
    std::vector<std::string> engineMessages;     // lines from GameEngine (if any)
};

// Not working atm
// Placeholder
    struct PendingCreation {
        enum class Step {
            ChooseType,
            ChooseMaxPlayers,
            ChooseRounds,
        };

        Step step = Step::ChooseType;

        std::vector<std::string> catalog;

        std::string gameType;
        GameSpecification spec;
        int maxPlayers = 0;
        int rounds = 0;
    };

    // Callbacks: bound by the Lobby, used for sending messages, broadcasting, or querying usernames
    std::function<void(networking::Connection, const std::string&)> addPendingMessage;
    std::function<void(const std::string&)> broadcastToLobby;
    std::function<std::optional<std::string>(networking::Connection)> getUserName;
    void handleCreateFlow(networking::Connection c, const std::optional<std::string>& inputOpt);
    void handleJoinFlow(networking::Connection c, const std::string& text);
    //void beginCreateFlow(networking::Connection c); // Begins the interactive "create session" process
    //void continueCreateFlow(networking::Connection c, const std::string& input); // Continues the "create session" interactive flow
    void joinSession(networking::Connection c, const std::string& code, const std::optional<std::string>& roleInput = std::nullopt); // Makes connection(user) join the session with the specified `code/ID`

    std::string listSessionsText() const; // Generates a text list of all active sessions (/list)

    // Parses and handles user command inputs
    // (/help, /create, /list, /join, /leave, /close, /start, /mute)
    void handleCommand(networking::Connection c, const std::string& cmdline);

    bool isInSession(networking::Connection c) const; // checks whether connection(user) is currently in any session
    std::string sessionOf(networking::Connection c) const; // retrieves the invite code / ID of the session that connection(user) is currently in
    std::vector<std::string> listActiveSessionsCodes() const; // returns a sorted list of invite codes for all active sessions
    std::vector<std::string> listActivePublicSessionCodes() const; // returns a sorted list of invite codes for all active public sessions 

    bool isCreating(networking::Connection c) const; // checks whether connection(user) is currently in the creation flow
    bool isJoining(networking::Connection c) const;
    void sendToSession(const std::string& code, const std::string& text); // Sends a text message to all members of the specified session (chat in room only)

    // Lobby mute control: determines whether a connection(user) in a session receives lobby broadcasts (/mute on|off)
    bool isLobbyMuted(networking::Connection c) const;
    void setLobbyMute(networking::Connection c, bool m);

    //parsing of the SocialGaming files into abstract syntax tree
    void parseSocialGamingFile(std::string filename);

    void setNamedUsers(std::unordered_map<networking::Connection,User, networking::ConnectionHash>* users);


	bool isOwnerOfSession(networking::Connection c, const std::string& code) const; // Does session exist? Is User the owner?

	void collectForEngineRemoval(const std::string& code, const std::vector<std::string>& playerNames, ExitResult& r);

	void removeUserFromSessionMaps(networking::Connection c);

	// Leave
	ExitResult leaveSession(networking::Connection c); // Makes connection(user) leave the current session
    void closeSession(ExitResult& r); // If connection(user) is the owner of its current session, close the session and return all members to the lobby


    // Commands
	void executeCmdLeave(networking::Connection c);
	// Work in Progress - implemented in Sprint 4
	//void executeCmdCreate(IOManager& io, networking::Connection c, const std::string& args);
    //void executeCmdJoin(IOManager& io, networking::Connection c, const std::string& args);


private:

	std::string getUserNameOrDefault(networking::Connection c); // Get User name or default "A user"

	// Game Engine
	GameEngine* getGameEngine(const std::string& code);
	const GameEngine* getGameEngine(const std::string& code) const;

    // Generates a unique 6-character invite code (A–Z, 0–9)
    // Ensures no conflict with existing sessions
    std::string generateSessionCode() const;
    void sendToSession(const GameSession& gs, const std::string& text); // broadcast to all members using a GameSession object directly

    // The reason for using unordered_map here is to enable lookup by key rather than sequential traversal
    std::unordered_map<std::string, GameSession> sessions_; // Map of all sessions
    //std::unordered_map<networking::Connection, std::string, networking::ConnectionHash> inSessionOf_; // Mapping of each connection(user) to its current session
    std::unordered_map<networking::Connection, std::string, networking::ConnectionHash> userCurrentSession_; // Mapping of each connection(user) to its current session
    std::unordered_map<networking::Connection, PendingCreation, networking::ConnectionHash> creating_; // Connections currently in the creation flow
    std::unordered_set<networking::Connection, networking::ConnectionHash> lobbyMuted_; // Lobby mute set, connections that are in a session and have muted lobby broadcasts

    std::unordered_map<networking::Connection, User, networking::ConnectionHash>* namedUsers_ = nullptr; // Pointer to the map of named users, set by Lobby
    std::unordered_map<networking::Connection, std::string, networking::ConnectionHash> joinAwaitingRole_;
};
