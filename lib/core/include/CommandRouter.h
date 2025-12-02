#pragma once

#include <string>
#include "Server.h"
#include "TimeStamp.h"

class Lobby;
class GameEngineManager;


/**
CommandRouter is a dispatcher used for all user-issued commands.

The CommandRouter is responsible for determining commands ('/<cmd>') and
routing to the correct subsystem (GEM, GE, Lobby).
**/

class CommandRouter {
public:
	// Constructs a CommandRouter object with references to Lobby and GameEngineManager
	CommandRouter(Lobby& lobby, GameEngineManager& gem);

	// Routes an incoming command to the correct subsystem.
	// In: the string input by the user is split into cmd (/<cmd>) and args (room ID, new name, etc)
	// Out: True if command was recognized and handled; False if unknown command
	bool route(networking::Connection c,
			   const std::string& cmd, // first input if starts with '/' by user
			   const std::string& args); // room code in '/join 123456' or name requested in '/name Alice'

private:
	Lobby& lobby_;	// Dependency injection
	GameEngineManager& gem_; // Dependency injection
	// Mapping of command names to handler functions
	// Each handler accepts
		// - networking::Connection c (the caller)
		// - std::string (the argument text; args from above)
	std::unordered_map<std::string, std::function<void(networking::Connection, const std::string&)>> commands_; // Map of commands to their respective handlers
};