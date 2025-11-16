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

// For testing
friend struct TestEngineManager;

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

struct JoinResult {
    bool success = false;
    std::string error;
    std::string code;
    std::string username;
};

struct StartResult {
    bool success = false;
    std::string error;
    std::string code;
    std::vector<std::string> engineLines;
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

    // TODO - Needs refactoring still
    void handleCreateFlow(networking::Connection c, const std::optional<std::string>& inputOpt);

    //parsing of the SocialGaming files into abstract syntax tree
    void parseSocialGamingFile(std::string filename);

    // Session Checking
    bool isInSession(networking::Connection c) const; // checks whether connection(user) is currently in any session
    std::string sessionOf(const std::string& code) const; // retrieves the invite code / ID of the session that connection(user) is currently in
    bool sessionExists(const std::string code) const;
    bool isOwnerOfSession(networking::Connection c, const std::string& code) const; // Does session exist? Is User the owner?

    // '/list' handling
    std::vector<std::string> listActivePublicSessionCodes() const; // returns a sorted list of invite codes for all active public sessions
    void executeCmdList(networking::Connection c);
    void executeCmdDebugList(networking::Connection c);

    // '/mute' handling
    bool isLobbyMuted(networking::Connection c) const;
    void setLobbyMute(networking::Connection c, bool m);
    void executeCmdMute(networking::Connection c, const std::string& arg);

	// '/leave' handling
	ExitResult leaveSession(networking::Connection c); // Makes connection(user) leave the current session
    void closeSession(ExitResult& r); // If connection(user) is the owner of its current session, close the session and return all members to the lobby
	void executeCmdLeave(networking::Connection c);
	void removeUserFromSessionMaps(networking::Connection c);
    void collectForEngineRemoval(const std::string& code, const std::vector<std::string>& playerNames, ExitResult& r);

    // '/join' handling
    JoinResult joinSession(networking::Connection c, const std::string& code, bool asPlayer);
    void executeCmdJoin(networking::Connection c, const std::string& arg);

    // '/start' handling
    StartResult startSession(networking::Connection c);
	void executeCmdStart(networking::Connection c);

    // room chat
    void executeCmdRoomChat(networking::Connection c, const std::string& message);

    // game actions
    void executeCmdGameAction(networking::Connection c, const std::string& move);



    bool isCreating(networking::Connection c) const; // checks whether connection(user) is currently in the creation flow
    bool isJoining(networking::Connection c) const;



	// TODO IO Command Handling

    // TODO Remove
    // Parses and handles user command inputs
    // (/help, /create, /list, /join, /leave, /close, /start, /mute)
    void handleCommand(networking::Connection c, const std::string& cmdline);
    void sendToSession(const std::string& code, const std::string& text); // Sends a text message to all members of the specified session (chat in room only)


	//void executeCmdCreate(IOManager& io, networking::Connection c, const std::string& args);
    //void executeCmdJoin(IOManager& io, networking::Connection c, const std::string& args);
    //void executeCmdLeave(IOManager& io, networking::Connection c, const std::string& args);
    //void executeCmdClose(IOManager& io, networking::Connection c, const std::string& args);
    //void executeCmdStart(IOManager& io, networking::Connection c, const std::string& args);
    //void executeCmdGame(IOManager& io, networking::Connection c, const std::string& args);
    //void executeCmdList(IOManager& io, networking::Connection c, const std::string& args);

private:
    // Private Helpers
	std::string getUserNameOrDefault(networking::Connection c); // Get User name or default "A user"
    void setUserRoom(networking::Connection c, const std::string& roomID);
	GameEngine* getGameEngine(const std::string& code);
	const GameEngine* getGameEngine(const std::string& code) const;
    std::string generateSessionCode() const; // Generates a unique 6-character invite code (A-Z, 0-9)
     void setNamedUsers(std::unordered_map<networking::Connection,User, networking::ConnectionHash>* users);

    void sendToSession(const GameSession& gs, const std::string& text); // broadcast to all members using a GameSession object directly

    // Data Members
    std::unordered_map<std::string, GameSession> sessions_; // Map of all sessions
    std::unordered_map<networking::Connection, std::string, networking::ConnectionHash> userCurrentSession_; // Mapping of each connection(user) to its current session
    std::unordered_map<networking::Connection, PendingCreation, networking::ConnectionHash> creating_; // Connections currently in the creation flow
    std::unordered_set<networking::Connection, networking::ConnectionHash> lobbyMuted_; // Lobby mute set, connections that are in a session and have muted lobby broadcasts
    std::unordered_map<networking::Connection, User, networking::ConnectionHash>* namedUsers_ = nullptr; // Pointer to the map of named users, set by Lobby
    std::unordered_map<networking::Connection, std::string, networking::ConnectionHash> joining_;
};
