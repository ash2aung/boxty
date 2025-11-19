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
			   const std::string& cmd,
			   const std::string& args);

private:
	Lobby& lobby_;
	GameEngineManager& gem_;
	static void splitCommand(
		const std::string& input,
		std::string& outCmd,
		std::string& outArgs
	);
};