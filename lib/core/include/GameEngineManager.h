#pragma once

#include "Server.h"
#include "GameSession.h"
#include "GameEngine.h"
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

class GameEngine;
class CommandRouter;



namespace networking { struct Message; }

// Responsible for managing the lifecycle and routing of all gams (GameSession):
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

struct ExitResult {                                // event handling for both '/leave' and '/close'
    bool wasInSession = false;                     // checks if in session
    bool wasOwnerOfSession = false;                // checks if is owner of session -> owner leaving will close a session as well
    bool sessionClosed = false;                    // did join/close successfully run
    std::string code;                              // room code
    std::string error;                             // error handling
    std::string leaveCaller;                       // User who used /leave command
    std::vector<std::string> removedPlayers;       // players disconnected because session closed
    std::vector<std::string> engineMessages;       // lines from GameEngine (if any)
};
struct JoinResult {                                 // event handling for '/join'
    bool success = false;                           // did join successfully run
    bool alreadyInSession = false;                  // is user already in a session -> if so, require leaving
    bool needsRoleChoice = false;                   // audience vs player
    std::string error;                              // error handling
    std::string code;                               // room code
    std::string username;                           // userName
};
struct StartResult {                                // event handling for '/start'
    bool success = false;                           // did start successfully run
    std::string error;                              // error handling
    std::string code;                               // room code
    GameOutput engineLines;                         // output from GameEngine

};
struct CreateResult {                               // event handling for '/create'
    enum class Status {
        Continue,     // still creating
        Prompt,       // send a prompt to user
        Error,        // bad input
        Complete      // session created
    } status;
    std::string prompt;   // for Prompt or Error
    std::string error;    // if status == Error
    std::string code;     // filled when Complete
};
// WISHLIST: Create a GameConfigurations struct to hold details for game
struct PendingCreation {                           // event handling for '/create' -> includes creating the actual game engine
    enum class Step {                              // current step of user
        ChooseGame,
        ChooseMaxPlayers,
        ChooseRounds,
        ChooseAudience,
        ChooseVisibility
    } step;
    std::vector<std::string> catalog;             // options
    std::string gameType;                         // chosen game
    GameSpecification spec;                       // specification object for the game chosen
    //int minPlayers = 0;                           // minimum players for the game
    int maxPlayers = 0;                           // maximum players for the game
    int rounds = 0;                               // how many rounds to play
    bool audienceAllowed = true;                  // are audience allowed => current default: allowed
    bool roomVisibility = true;                 // is the room visible to all?
};

    // For output to Players within a session
    std::vector<std::pair<std::string, networking::Connection>> getPlayers(const GameSession& session) const;

    // TODO These will change with IOManager implementation
    std::function<void(networking::Connection, const std::string&)> addPendingMessage;
    std::function<void(const std::string&)> broadcastToLobby;
    std::function<std::optional<std::string>(networking::Connection)> getUserName;

    //void setNamedUsers(std::unordered_map<networking::Connection,User, networking::ConnectionHash>* users);    // Sets user name
    void setUserName(std::unordered_map<networking::Connection,User, networking::ConnectionHash>* users);    // Sets user name


    // TODO Work in progress - not finalized
    void parseSocialGamingFile(std::string filename);    //parsing of the SocialGaming files into abstract syntax tree

    // CommandRouter
    void setCommandRouter(CommandRouter* router) { router_ = router; }

    // Session Referencing
    bool isInSession(networking::Connection c) const; // checks whether connection(user) is currently in any session
    std::string sessionOf(const networking::Connection c) const; // retrieves the invite code / ID of the session that connection(user) is currently in
    bool sessionExists(const std::string code) const; // ensures session exists, error handling
    bool isOwnerOfSession(networking::Connection c, const std::string& code) const; // Does session exist? Is User the owner?
    bool isSessionPublic(const std::string& code) const;

    // '/create' handling
    CreateResult handleChooseGame(PendingCreation& pc, const std::string& t); // Step 1: Choose which game to create
    CreateResult handleChooseMaxPlayers(PendingCreation& pc, const std::string& t); // Step 2: Choose minimum and maximum players
    CreateResult handleChooseRounds(PendingCreation& pc, const std::string& t); // Step 3: Choose how many rounds to play
    CreateResult handleChooseAudience(PendingCreation& pc, const std::string& t); // Step 4: Choose if audience is allowed
    CreateResult handleChooseVisibility(PendingCreation& pc, const std::string& t); // Step 5: Choose if game is visible via 'public'
    std::string finalizeCreation(networking::Connection c, PendingCreation& pc); // Step 6: Finalize game, create game engine and game session
    void executeCmdCreate(networking::Connection c, const std::string& input); // COMMAND: Starts the creation process

    // '/list' handling
    std::vector<std::string> listActivePublicSessionCodes() const; // returns a sorted list of invite codes for all active public sessions
    void executeCmdList(networking::Connection c); // COMMAND: shows list of all public sessions

    // '/mute' handling
    bool isLobbyMuted(networking::Connection c) const; // checks if user has lobby muted
    void setLobbyMute(networking::Connection c, bool m); // sets mute functionality of lobby chat
    void executeCmdMute(networking::Connection c, const std::string& arg); // COMMAND: calls mute function

	// '/leave' handling
	ExitResult leaveSession(networking::Connection c); // removes the user from the session
    void closeSession(ExitResult& r); // If user is the owner of its current session, close the session and return all members to the lobby
	void executeCmdLeave(networking::Connection c); // COMMAND: calls Leave (acts the same, one just ensures proper closing of session if user that calls is host)
    void executeCmdClose(networking::Connection c); // COMMAND: calls Close (acts the same, one just ensures proper closing of session if user that calls is host)
	void removeUserFromSessionMaps(networking::Connection c); // removes user from the session maps
    void collectForEngineRemoval(const std::string& code, const std::vector<std::string>& playerNames, ExitResult& r); // stores players for removing from session

    // '/join' handling
    JoinResult joinSession(networking::Connection c, const std::string& code, std::optional<bool> asPlayer = std::nullopt); // adds a user to a session
    void executeCmdJoin(networking::Connection c, const std::string& input); // COMMAND: calls Join

    // '/start' handling
    StartResult startSession(networking::Connection c); // If user is host, they can begin the game -> standard player cannot start a session
	void executeCmdStart(networking::Connection c); // COMMAND: begins gameplay

    // room chat
    void executeCmdRoomChat(networking::Connection c, const std::string& message); // chat for the room / session

    // '/<action>'
    void executeCmdGameAction(networking::Connection c, const std::string& move); // COMMAND: game actions (imported from GameSpecification object) for individual games will be called

    // '/game'
    void executeCmdGame(networking::Connection c);

    // debugs
    void executeCmdDebug(networking::Connection c); // COMMAND : shows current game status
    void executeCmdDebugList(networking::Connection c); // COMMAND: shows list of all public and private sessions
    void executeCmdDebugCreate(networking::Connection c); // COMMAND: quick create of RPS, 2 players, 3 rounds, public, audience allowed

    void onDisconnect(networking::Connection c); // Removes User from mappings and sessions when disconnecting from the server
    // Flow checks
    bool isCreating(networking::Connection c) const; // checks if user is in the creation flow
    bool isJoining(networking::Connection c) const; // checks if user is in the join flow


    // IOManager will use these functions to remain disconnected from User mappings
    // TODO Rename for clarity
    void deliverToSession(const GameSession& gs, const std::string& text); // Delivers a message to all players in a session
    void sendToRoom(const std::string& code, const std::string& message);
    void sendToGameSession(const GameSession& gs, const std::string& message);
    void deliverEngineOutput(const std::string& code, const GameOutput& out);

private:
    // Private Helpers
	std::string getUserNameOrDefault(networking::Connection c); // Get User name or default "A user"
    void setUserRoom(networking::Connection c, const std::string& roomID); // sets User room when joining a session
	GameEngine* getGameEngine(const std::string& code); // returns pointer to Game Engine
	const GameEngine* getGameEngine(const std::string& code) const; // returns pointer to Game Engine
    std::string generateSessionCode() const; // Generates a unique 6-character invite code (A-Z, 0-9)
    CommandRouter* router_ = nullptr;

    // Data Members
    std::unordered_map<std::string, GameSession> sessions_; // Map of all sessions
    std::unordered_map<networking::Connection, std::string, networking::ConnectionHash> userCurrentSession_; // Mapping of each connection(user) to its current session
    std::unordered_map<networking::Connection, PendingCreation, networking::ConnectionHash> creating_; // Connections currently in the creation flow
    std::unordered_set<networking::Connection, networking::ConnectionHash> lobbyMuted_; // Lobby mute set, connections that are in a session and have muted lobby broadcasts
    std::unordered_map<networking::Connection, User, networking::ConnectionHash>* users_ = nullptr; // Pointer to the map of named users, set by Lobby
    std::unordered_map<networking::Connection, std::string, networking::ConnectionHash> joining_; // Connections currently in the joining flow
    std::unordered_map<networking::Connection, std::string, networking::ConnectionHash> joinConfirm_; // Users who are currently trying to join a game from within a game
};
