#pragma once

#include "Server.h"
#include "GameSession.h"
#include "GameEngineManager.h"
#include "User.h"

#include <unordered_map>
#include <unordered_set>
#include <deque>
#include <string>
#include <optional>

// Forward declarations
class IOManager;
//class GameEngineManager;

// The Lobby class is responsible for managing the overall lobby logic:
// - Tracks connected users (named / unnamed)
// - Receives and processes messages (chat / commands)
// - Interacts with GameSessionManager to manage game sessions and commands (handleCommand function is in GameSessionManager.cpp)

// To achieve this, the following modifications were made in chatserver.cpp:
// 1. Create a global instance of the Lobby.
// 2. In onConnect / onDisconnect, call lobby.onConnect(c) and lobby.onDisconnect(c) to handle connection events.
// 3. In processMessages, pass incoming messages first to lobby.onMessage(...); if it returns false, treat them as regular chat messages instead.
// 4. In the main loop, add lobby.exportPendingMessages(outgoing) to transfer pending messages to server.send(outgoing) for sending to clients.

class Lobby {
public:

    std::optional<std::string> validateNameRequest(const std::string& name) const; // Checks validation of name choice
    bool isNameTaken(const std::string& name) const; // Checks whether a username is already taken
    bool isNameValid(const std::string& name) const; // unified username validation

    bool setUserName(networking::Connection c, const std::string& name);
    void addUser(networking::Connection c, const std::string& name);

    bool executeCommand(networking::Connection c, const std::string& comd, const std::string& arg);

    void onConnect(networking::Connection c); // Called when a new client connects: sets the welcome message and requests a username
    void onDisconnect(networking::Connection c); // Called when a client disconnects: cleans up user data and broadcasts a leave message
    bool onMessage(networking::Connection c, const std::string& text); // Called when a message is received from a client (username setup, chat, commands, etc.), returns true if the message has been handled
    void exportPendingMessages(std::deque<networking::Message>& outbox); // Exports the queue of pending messages to 'outbox' (for the server to send to each client)

    std::optional<std::string> getName(networking::Connection c) const; // Retrieves the username associated with a specific connection (returns nullopt if unnamed)

    // Broadcasts a chat message to the lobby (initiated by a specific user (Connection c))
    // Connection c represents an established client connection (user), which consists of a digital ID (an identifier)
    // During onConnect, namedUsers_[c] will bind the user to a username entered by the user.
    void chat(networking::Connection c, const std::string& text); 
    std::vector<std::string> listActiveSessionCodes() const; // Returns a list of all active GameSession invite codes
    std::vector<std::string> listActivePublicSessionCodes() const; // Returns a list of usernames currently in the process of creating a game session

    // Commands
	// Work in Progress - implemented in Sprint 4
    //void executeCmdHelp(IOManager& io, networking::Connection c, const std::string& args);
    //void executeCmdName(IOManager& io, networking::Connection c, const std::string& args);
    //void executeCmdList(IOManager& io, networking::Connection c, const std::string& args);
    void executeCmdHelp(networking::Connection c);
    void executeCmdName(networking::Connection c, const std::string& arg);
    void executeCmdWho(networking::Connection c);
    //void executeLobbyChat(networking::Connection c, const std::string& msg);

private:
    std::string getOnlineUsersList() const; // Get online users list
    void addPendingMessage(networking::Connection c, const std::string& text); // Adds a pending message to a specific connection (adds to the pending_ queue)
    void broadcastMessage(const std::string& text); // Broadcasts a message to all online users (filters out users who are in a game and have muted lobby chat)

    std::unordered_set<networking::Connection, networking::ConnectionHash> unnamedConnections_; // Set of unnamed users (just connected, username not yet set)
    std::unordered_map<networking::Connection, User, networking::ConnectionHash> namedUsers_; // Mapping of named users: Connection → User
    std::deque<networking::Message> pending_; // Queue of pending messages (internal buffer within the Lobby)

    // Utility function: removes leading and trailing whitespace from a string, so if user input [bob  ], their name will be set as [bob], while not [bob  ]
    static std::string trimWhitespace(std::string s); 

    //GameEngineManager* gem_; // will be created as a pointer when implementing IOManager
	GameEngineManager gem_;
    bool handleLocalCommand(networking::Connection c, const std::string& text);

    // makes public call for testing
    // tga
#ifdef UNIT_TEST
public:
    bool test_isNameTaken(const std::string& name) const { return isNameTaken(name); }
    bool test_isNameValid(const std::string& name) const { return isNameValid(name); }
#endif
};