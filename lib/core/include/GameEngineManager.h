#pragma once

#include "ValueType.h"
#include "Server.h"
#include "GameSession.h"
#include "GameEngine.h"
#include "User.h"
#include "GameSpecification.h"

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

/*
 * GameEngineManager
 * --------------------------------------------------------------------
 * Responsible for managing the entire lifecycle of multiplayer game
 * sessions, including:
 *   - Creating sessions (/create)
 *   - Starting gameplay (/start)
 *   - Restarting gameplay (/restart)
 *   - Joining and leaving sessions (/join, /leave)
 *   - Closing sessions (/close)
 *   - Routing in-session chat
 *   - Delivering GameEngine output to players & audience
 *   - Tracking multi-step flows (create/join/restart)
 *   - Mapping users to sessions
 */


// TODO WISHLIST: Creating an IOManager to handle all IO related to the server, including:
// - Chat
// - Game Output / Input
// - System Output / Input
// - Creating full GameOutput class with priority message management
// in order to decouple the GameEngineManager from the networking layer and allow for more flexibility in future.



class GameEngineManager {
public:

// For testing
friend struct TestEngineManager;


// =============================================================
// Result Structs Used With Multistep Flows
// =============================================================

// Returned when calling /leave or /close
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
// Returned when calling /join.
struct JoinResult {                                 // event handling for '/join'
    bool success = false;                           // did join successfully run
    bool alreadyInSession = false;                  // is user already in a session -> if so, require leaving
    bool needsRoleChoice = false;                   // audience vs player
    std::string error;                              // error handling
    std::string code;                               // room code
    std::string username;                           // userName
};
// Returned when calling /start.
struct StartResult {                                // evenxt handling for '/start'
    bool success = false;                           // did start successfully run
    std::string error;                              // error handling
    std::string code;                               // room code
    GameOutput engineLines;                         // output from GameEngine
	bool isActive = false;							// has the game started already
};
// Returned during game creation sequence.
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

// TODO WISHLIST: Create a GameConfigurations struct to hold details for game to separate the flow and game specifications

// Temporary structure holding /create state for a single user.
struct PendingCreation {                           // event handling for '/create' -> includes creating the actual game engine
    enum class Step {                              // current step of user
        ChooseType,
		ChooseMaxPlayers,
		Configuring,
		ChooseVisibility
    } step = Step::ChooseType;
	// default init
    std::vector<std::string> catalog;             // options
    std::string gameType;                         // chosen game
    GameSpecification spec;                       // specification object for the game chosen
    //int minPlayers = 0;                           // minimum players for the game
    int maxPlayers = 0;                           // maximum players for the game
    int rounds = 0;                               // how many rounds to play
    bool audienceAllowed = true;                  // are audience allowed => current default: allowed
    bool roomVisibility = true;                   // is the room visible to all?
	std::vector<std::string> configKeys;
	size_t configIndex = 0;
	std::unordered_map<std::string, ValueTypeWrapper> gatheredConfigs;
};


	// Gets all players (name + connection) in a given game session
	// In: GameSession reference
	// Return: vector of (player name, connection ID)
    std::vector<std::pair<std::string, networking::Connection>> getPlayers(const GameSession& session) const;

	// TODO Wishlist: IOManager will handle (addPendingMessage, broadcastToLobby)

	// Sends a message to an individual user
	// In: Connection ID, Message Text
	// Return: None
    std::function<void(networking::Connection, const std::string&)> addPendingMessage;

	// Broadcasts a message to the lobby
	// In: Message Text
	// Return: None
    std::function<void(const std::string&)> broadcastToLobby;

	// Retrieves a username from Lobby
	// In: Connection ID
	// Return: optional string username
    std::function<std::optional<std::string>(networking::Connection)> getUserName;

	// Sets pointer to map of named users (provided by Lobby)
	// In: Pointer to user map
	// Return: None
    void setUserName(std::unordered_map<networking::Connection,User, networking::ConnectionHash>* users);    // Sets user name

    // CommandRouter
	// Used to direct commands from the User, through Lobby, to correct GameEngineManager function
    void setCommandRouter(CommandRouter* router) { router_ = router; }

    // Checks if user is currently in (any) session
	// In: Connection ID
	// Return: true if in (any) session
	bool isInSession(networking::Connection c) const;

	// Gets the session code a user belongs to
	// In: Connection ID
	// Return: session code or empty string
    std::string sessionOf(const networking::Connection c) const;

	// Checks if a session exists
	// In: Session code
	// Return: true if exists
    bool sessionExists(const std::string code) const;

	// Checks if a given connection is the owner of a session
	// In: Connection ID, Session code
	// Return: true if user is owner
    bool isOwnerOfSession(networking::Connection c, const std::string& code) const;

	// Checks if a session is public
	// In: Session code
	// Return: true if public
    bool isSessionPublic(const std::string& code) const;


	// -------------------------------------------------------------------------
	// CREATE COMMAND
	// -------------------------------------------------------------------------

	// In: Connection ID, PendingCreation object
	// Return: generated session code
	std::string finalizeCreation(networking::Connection c, PendingCreation& pc);

	// Ash's implementation
	void handleCreateFlow(networking::Connection c, const std::optional<std::string>& inputOpt);

	// COMMAND: Handles the full /create workflow
	// In: Connection ID, Input text
	// Return: None
	void executeCmdCreate(networking::Connection c, const std::string& input);

	// -------------------------------------------------------------------------
	// LIST COMMAND
	// -------------------------------------------------------------------------

	// Gets all active public session codes
	// In: None
	// Return: vector of session codes
	std::vector<std::string> listActivePublicSessionCodes() const;

	// COMMAND: Sends the list of all public sessions to the user
	// In: Connection ID
	// Return: None
	void executeCmdList(networking::Connection c);

	// -------------------------------------------------------------------------
	// MUTE COMMAND
	// -------------------------------------------------------------------------

	// Checks if user has muted lobby messages
	// In: Connection ID
	// Return: true if muted
    bool isLobbyMuted(networking::Connection c) const;

	// Sets the mute state for a user
	// In: Connection ID, mute state
	// Return: None
    void setLobbyMute(networking::Connection c, bool m);

	// COMMAND: Handles /mute on | off
	// In: Connection ID, argument
	// Return: None
    void executeCmdMute(networking::Connection c, const std::string& arg); // COMMAND: calls mute function


	// -------------------------------------------------------------------------
	// LEAVE / CLOSE SESSION
	// -------------------------------------------------------------------------

	// Removes user from a session
	// In: Connection ID
	// Return: ExitResult describing outcome
	ExitResult leaveSession(networking::Connection c);

	// Closes a session (only owner allowed)
	// In: ExitResult reference
	// Return: None
	void closeSession(ExitResult& r);

	// COMMAND: /leave
	// In: Connection ID
	// Return: None
	void executeCmdLeave(networking::Connection c);

	// COMMAND: /close
	// In: Connection ID
	// Return: None
	void executeCmdClose(networking::Connection c);

	// Removes all session mappings related to a user
	// In: Connection ID
	// Return: None
	void removeUserFromSessionMaps(networking::Connection c);

	// Removes one or more players from a game engine during session exit
	// In: Session code, Names to remove, ExitResult reference
	// Return: None
	void collectForEngineRemoval(const std::string& code, const std::vector<std::string>& playerNames, ExitResult& r);


	// -------------------------------------------------------------------------
	// JOIN SESSION
	// -------------------------------------------------------------------------

	// Joins a session as either player or audience
	// In: Connection ID, Session code, optional flag indicating player/audience
	// Return: JoinResult describing outcome
	JoinResult joinSession(networking::Connection c, const std::string& code, std::optional<bool> asPlayer = std::nullopt);

	// COMMAND: /join
	// In: Connection ID, Input text
	// Return: None
	void executeCmdJoin(networking::Connection c, const std::string& input);

	// -------------------------------------------------------------------------
	// START SESSION
	// -------------------------------------------------------------------------

	// Starts gameplay (owner only)
	// In: Connection ID
	// Return: StartResult containing engine output
	StartResult startSession(networking::Connection c);

	// COMMAND: /start
	// In: Connection ID
	// Return: None
	void executeCmdStart(networking::Connection c);

	// -------------------------------------------------------------------------
	// RESTART SESSION
	// -------------------------------------------------------------------------

// TODO reset game state fixes once GameState and GameEngine implementation is finished.
// Currently may not be reset to original GameState

	// Handles restart confirmation from user to avoid accidental restarts
	// In: Connection ID, input from user for answer
	// Return: None
	void handleRestartConfirmation(networking::Connection c, const std::string& args);

	// COMMAND: /restart
	// In: Connection ID, Room ID
	// Return: None
	void executeCmdRestart(networking::Connection c);

	// Restarts gameplay (owner only)
	// In: Connection ID, Session ID
	// Return: RestartResult containing engine output
	void restartSession(networking::Connection c, const std::string& code);

	// -------------------------------------------------------------------------
	// SESSION CHAT AND GAME ACTIONS
	// -------------------------------------------------------------------------

	// Sends a chat message to the session room
	// In: Connection ID, Message Text
	// Return: None
	void executeCmdRoomChat(networking::Connection c, const std::string& message);

	// Executes a user’s game action (e.g., /Rock)
	// In: Connection ID, Move text
	// Return: None
	void executeCmdGameAction(networking::Connection c, const std::string& move);

	// Shows game state + available actions
	// In: Connection ID
	// Return: None
	void executeCmdGame(networking::Connection c);

	// -------------------------------------------------------------------------
	// Game Help
	// -------------------------------------------------------------------------

	// Shows game help information
	// In: Connection ID
	// Return: None
	void executeCmdGameHelp(networking::Connection c);

	// -------------------------------------------------------------------------
	// Disconnect Handler + Flow Checks
	// -------------------------------------------------------------------------

	// Called when user disconnects; cleans up all mappings
	// In: Connection ID
	// Return: None
	void onDisconnect(networking::Connection c);

	// Checks if user is in the creation flow
	// In: Connection ID
	// Return: true if creating
	bool isCreating(networking::Connection c) const;

	// Checks if user is in the joining flow
	// In: Connection ID
	// Return: true if joining
	bool isJoining(networking::Connection c) const;

	// Checks if user is in the restart flow
	// In: Connection ID
	// Return: true if joining
	bool isRestarting(networking::Connection c) const;

	// Finds a connection ID by username
	// In: Username
	// Return: optional Connection ID; testing purposes
	std::optional<networking::Connection> findConnectionByName(const std::string& name) const;

	// Sends a(n internal) message to all PLAYERS within a game session (Only players)
	// In: GameSession, Message Text
	// Return: None
	void broadcastToPlayers(const GameSession& gs, const std::string& message);

	// Sends a(n internal) message to all Users within a game session (audience AND players)
	// In: Session code, Message Text
	// Return: None
	void broadcastToSession(const std::string& code, const std::string& message);

	// Sends a(n internal) message to all Users within a game session (audience AND players)
	// In: GameSession, Message Text
	// Return: None
	void broadcastToSession(const GameSession& gs, const std::string& msg);

	// Sends chat message to all Users within a room (audience AND players)
	// In: Session code, Message Text
	// Return: None
	void sendChatMessage(const std::string& code, const std::string& msg);

	// Sends both private + public GameEngine output to correct targets
	// In: Session code, GameOutput
	// Return: None
	void deliverEngineOutput(const std::string& code, const GameOutput& out);

	// -------------------------------------------------------------------------
	// DEBUG COMMANDS
	// -------------------------------------------------------------------------


    // COMMAND: Automatically adds all existing players to session.
    // Reason: Laziness, ease of testing, and formally: Dev tool used to quickly add all players to a session for testing purposes.
    void executeCmdDebugAdd(networking::Connection c);

	// COMMAND: Shows detailed debug info about the current users,
	// including room, mute state, creation/join flow, etc.
	// Reason: Dev tool used to inspect internal state of a single user.
	void executeCmdDebugLobby(networking::Connection c);

	// COMMAND: Lists all active sessions, public and private, with full details.
	// Reason: Dev tool for inspecting every running game session.
	void executeCmdDebugList(networking::Connection c);

	// COMMAND: Instantly creates a Rock-Paper-Scissors debug session
	// (hardcoded values: 2 players, 3 rounds, public, audience allowed).
	// Reason: Dev shortcut to quickly create a test game without running /create flow over and over
	void executeCmdDebugCreate(networking::Connection c);

	// COMMAND: Shows detailed debug info about the current game engine
	// Reason: Dev tool used to inspect internal state of a single game engine.
	void executeCmdDebugGame(networking::Connection c);

private:

	// Iterates over all users in a game session
	// In: GameSession obj, Message text
	// Return: None
	void deliverToSession(const GameSession& gs, const std::string& text);

	// Gets username or fallback of "A user"
	// In: Connection ID
	// Return: username or default
	std::string getUserNameOrDefault(networking::Connection c);

	// Sets the user's current room ID
	// In: Connection ID, Room ID
	// Return: None
	void setUserRoom(networking::Connection c, const std::string& roomID);

	// Gets the GameEngine instance for a session
	// In: Session code
	// Return: pointer to GameEngine or nullptr
	GameEngine* getGameEngine(const std::string& code);
	const GameEngine* getGameEngine(const std::string& code) const;

	// Generates a unique 6-character session code (A–Z, 0–9)
	// In: None
	// Return: generated code
	std::string generateSessionCode() const;

	// Pointer to the shared CommandRouter instance
	// Reason: Allows GEM to forward non-gameplay commands to router
	CommandRouter* router_ = nullptr;

	// Stores all currently active game sessions.
	// Key: session code
	// Value: GameSession object
	// Reason: This is the authoritative list of all active rooms that exist on the server.
	std::unordered_map<std::string, GameSession> sessions_;

	// Maps each user connection to the session code they are currently inside.
	// Key: Connection ID
	// Value: Session code
	// Reason: Allows GEM to instantly know “which room is this user in?” for routing chat, actions, etc.
	std::unordered_map<networking::Connection, std::string, networking::ConnectionHash> userCurrentSession_;

	// Tracks users who are in the middle of the /create workflow.
	// Key: Connection ID
	// Value: PendingCreation struct describing their current step
	// Reason: Allows /create to behave as a multi-step prompted process.
	std::unordered_map<networking::Connection, PendingCreation, networking::ConnectionHash> creating_;

	// Tracks users who have muted lobby messages while inside a session.
	// Key: Connection ID
	// Reason: Prevents the lobby from spamming users who prefer not to see off-topic chat during a game.
	std::unordered_set<networking::Connection, networking::ConnectionHash> lobbyMuted_;

	// Pointer to the Lobby's registered user map.
	// Reason: Allows GEM to read/write username + roomID info without owning Lobby state directly.
	std::unordered_map<networking::Connection, User, networking::ConnectionHash>* users_ = nullptr;

	// Tracks users who initiated /join and must choose player vs audience.
	// Key: Connection ID
	// Value: Session code they are trying to join
	// Reason: Enables the multi-step join flow when user must pick a role.
	std::unordered_map<networking::Connection, std::string, networking::ConnectionHash> joining_;

	// Tracks users who are trying to join a new session while still inside another one.
	// Key: Connection ID
	// Value: Target session code they want to join
	// Reason: Supports “Leave this session and join X? (yes/no)” confirmation flow.
	std::unordered_map<networking::Connection, std::string, networking::ConnectionHash> joinConfirm_;

	// Tracks users who are trying to restart a session
	// Key: Connection ID
	// Value: Target session code they want to restart
	// Reason: Enables the multi-step restart flow to ask for confirmation and to reset the game state.
	std::unordered_map<networking::Connection, std::string, networking::ConnectionHash> restarting_;

	std::unordered_map<std::string, std::unique_ptr<GameEngine>> g_sessionEngines;
};
