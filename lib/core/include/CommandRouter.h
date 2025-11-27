#pragma once

#include <string>
#include "Server.h"
#include "TimeStamp.h"

class Lobby;
class GameEngineManager;

class CommandRouter {
public:
	CommandRouter(Lobby& lobby, GameEngineManager& gem);

	bool route(networking::Connection c,
			   const std::string& cmd, // first input if starts with '/' by user
			   const std::string& args); // room code in '/join 123456' or name requested in '/name Alice'

private:
	Lobby& lobby_;	// Dependency injection
	GameEngineManager& gem_; // Dependency injection
	std::unordered_map<std::string, std::function<void(networking::Connection, const std::string&)>> commands_; // Map of commands to their respective handlers
};