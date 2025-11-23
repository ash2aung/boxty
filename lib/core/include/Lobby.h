#pragma once

#include "Server.h"
#include "GameSession.h"
#include "GameEngineManager.h"
#include "User.h"
#include "CommandRouter.h"

#include <unordered_map>
#include <unordered_set>
#include <deque>
#include <string>
#include <optional>

// Forward declarations
class IOManager;
class CommandRouter;
//class GameEngineManager;

class Lobby {
public:

    // -----------------------------------------------------------------------------
    //  Lifecycle
    // -----------------------------------------------------------------------------

	// Called when a User conects to the server
	// In: Connection ID
	// Return: None
    void onConnect(networking::Connection c);

	// Called when a User disconnects from the server
	// In: Connection ID
	// Return: None
    void onDisconnect(networking::Connection c);

	// Called when a User sends a message to the server
	// In: Connection ID, Message Text
	// Return: true if message was handled
    bool onMessage(networking::Connection c, const std::string& text);

	// Moves all pending messages to the server outbox
	// In: output deque
	// Return: None
    void exportPendingMessages(std::deque<networking::Message>& outbox);

    // -----------------------------------------------------------------------------
    //  User queries
    // -----------------------------------------------------------------------------

	// Retrieves a User object for connection
	// In: Connection ID
	// Return: pointer to a User object
    User* getUser(networking::Connection c);

	// Gets the username for a connection (if registered)
	// In: Connection ID
	// Return: optional string containing username
    std::optional<std::string> getName(networking::Connection c) const;

	// Checks if the connection is registered
	// In: Connection ID
	// Return: true if registered
    bool isUnregistered(networking::Connection c) const;

	// Gets a list of all registered users who are actively connected
	// In: None
	// Return: string containing a list of usernames
    std::string getOnlineUsersList() const;

	// Checks if the connection is in the renaming process
	// In: Connection ID
	// Return: true if in renaming process
	bool isRenaming(networking::Connection c) const;

	// Sets a username for a registered user
	// In: Connection ID, New Username
	// Return: true if user existed and name was set successfully
    bool setUserName(networking::Connection c, const std::string &name);

    // -----------------------------------------------------------------------------
    //  Command handling (via CommandRouter)
    // -----------------------------------------------------------------------------

	// Pointer to the shared CommandRouter instance
	// Reason: Lobby parses commands and sends to CommandRouter for execution
    CommandRouter* router_;

	// Sets the current CommandRouter instance
	// In: Pointer to CommandRouter
	// Return: None
    void setCommandRouter(CommandRouter* router) {    router_ = router;    }

	// Splits raw input into a command and it's arguments
	// In: Raw input text
    // Return: None
	void splitUserInput(const std::string& text, std::string& outCmd, std::string& outArgs);

	// Sends the help mesasge to the calling user
	// In: Connection ID
	// Return: None
    void executeCmdHelp(networking::Connection c);

	// Handles naming or renaming comand from a user
	// In: Connection ID, New Username
	// Return: None
    void executeCmdName(networking::Connection c, const std::string& nameCandidate);

	// Lists all online users in chat window
	// In: None
	// Return: None
    void executeCmdWho(networking::Connection c);

    // -----------------------------------------------------------------------------
    //  Lobby Chat
    // -----------------------------------------------------------------------------

	// Sends a chat message to the lobby chat
	// In: Connection ID, Message Text
	// Return: None
	void executeCmdLobbyChat(networking::Connection c, const std::string& text);

    // -----------------------------------------------------------------------------
    //  GameEngineManager passthrough
    // -----------------------------------------------------------------------------

	// Binds all GEM callback functions to Lobby handlers
	// In: None
	// Return: None
	void bindGemCallbacks();

	// Assigns the shared GameEngineManager
	// In: Pointer to GameEngineManager
	// Return: None
    void setGameEngineManager(GameEngineManager* gem) { gem_ = gem; }

	// Returns a list of all active session codes (public and private)
	// In: None
	// Return: vector of session codes
    std::vector<std::string> listActiveSessionCodes() const;

	// Returns a list of all active public session codes
	// In: None
	// Return: vector of session codes
    std::vector<std::string> listActivePublicSessionCodes() const;

	// For `applyUserName()`
	enum class NameChangeResult { Renamed, NewlyRegistered };

private:

    // -----------------------------------------------------------------------------
    //  Internal User Management
    // -----------------------------------------------------------------------------

	// Registers a new user in the Lobby
	// In: Connection ID, Username
	// Return: None
    void addRegisteredUser(networking::Connection c, const std::string& name);

	// Removes a User from the Lobby
	// In: Connection ID
	// Return: None
    bool removeRegisteredUser(networking::Connection c);

	// Applies a new username to a User
	// In: Connection ID, New Username
	// Return: NameChangeResult
    NameChangeResult applyUserName(networking::Connection c, const std::string& name);

	// Announces a new user (or renamed user) in the Lobby
	// In: Username
	// Return: None
    void announceUserJoined(const std::string& name);

    // -----------------------------------------------------------------------------
    //  Name Validation helpers
    // -----------------------------------------------------------------------------

	// Rejects commands from users who are not yet registered
	// In: Connection ID
	// Return: None
    void rejectCommandBeforeNaming(networking::Connection c);

	// Validates a proposed username
	// In: Username
	// Return: Optional error message if invalid, empty string if valid
    std::optional<std::string> validateNameRequest(const std::string& name) const;

	// Checks if a proposed username is valid and not already taken
	// In: Username
	// Return: true if valid
    bool isNameValid(const std::string& name) const;
    bool isNameTaken(const std::string& name) const;

    // -----------------------------------------------------------------------------
    //  Output plumbing (temporary until IOManager)
    // -----------------------------------------------------------------------------

	// Queues a message
	// In: Connection ID, Message Text
	// Return: None
    void addPendingMessage(networking::Connection c, const std::string& text);

	// Broadcasts a message to all users in the Lobby
	// In: Message Text
	// Return: None
    void broadcastMessage(const std::string& text);

    // -----------------------------------------------------------------------------
    //  Utility //TODO Move to IOManager
    // -----------------------------------------------------------------------------

	// Trims whitespace from both ends of a string
	// In: String
	// Return: Trimmed string
    std::string trimWhitespace(std::string s);

    // -----------------------------------------------------------------------------
    //  Internal State Members (not shown but implied)
    // -----------------------------------------------------------------------------

	// Stores all Users who have successfully chosen a Username
	// Key: Connection ID
	// Value: User object
	// Reason: Used for all lobby logic after a user has registered
    std::unordered_map<networking::Connection, User, networking::ConnectionHash> registeredConnections_;

	// Stores connections that have connected but NOT chosen a username yet.
	// When a name is accepted, the connection is moved from this set into registeredConnections_.
	// Reason: Prevents unnamed users from executing commands, chat, etc.
    std::unordered_set<networking::Connection, networking::ConnectionHash> unregisteredConnections_;

	// Stores users currently in the renaming process flow
	// Reason: Allows multi-step behaviour for `/name` without mixing with normal chat input
    std::unordered_set<networking::Connection, networking::ConnectionHash> renaming_;

	// Outgoing message queue for the Lobby
	// Lobby stores messages here until they are sent to the server
	// Reason: Decouples message creation from message sending
    std::deque<networking::Message> pending_;

	// Pointer to the shared GameEngineManager instance
	// Reason: Allows Lobby to call GEM functions without exposing GEM internals
		// - forward commands (create/join/leave etc)
		// - bind callbacks (addPending, broadcastToLobby, getUserName)
		// - query session visibility and who is a member of each session
	GameEngineManager* gem_;

};