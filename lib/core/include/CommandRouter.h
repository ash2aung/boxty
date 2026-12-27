#pragma once

#include <functional>
#include <string>
#include <unordered_map>
#include "Server.h"

class Lobby;
class GameEngineManager;

/**
CommandRouter is a dispatcher used for all user-issued text commands.

It takes a command such as "/join" with its arguments and passes it to the
Lobby or the GameEngineManager. Inside a session, any other command is taken
as an answer to the game's question, such as "/Rock".
**/
class CommandRouter {
public:
	CommandRouter(Lobby& lobby, GameEngineManager& gem);

	// cmd is the first word with its slash, args is the rest of the line
	void route(networking::Connection c, const std::string& cmd, const std::string& args);

private:
	GameEngineManager& gem_;
	using Handler = std::function<void(networking::Connection, const std::string&)>;
	std::unordered_map<std::string, Handler> commands_;
};
