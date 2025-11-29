#include "CommandRouter.h"
#include "Lobby.h"
#include "GameEngineManager.h"
#include <algorithm>
#include <sstream>


CommandRouter::CommandRouter(Lobby& lobby, GameEngineManager& gem)
    : lobby_(lobby), gem_(gem) { // Command Mapping
    // Lobby commands
    commands_["/help"]        = [this](auto c, auto a){ lobby_.executeCmdHelp(c); };
    commands_["/name"]        = [this](auto c, auto a){ lobby_.executeCmdName(c, a); };
    commands_["/who"]         = [this](auto c, auto a){ lobby_.executeCmdWho(c); };
    commands_["/lobby"]       = [this](auto c, auto a){ lobby_.executeCmdLobbyChat(c, a); };
    // GEM commands
    commands_["/create"]      = [this](auto c, auto a){ gem_.executeCmdCreate(c, a); };
    commands_["/join"]        = [this](auto c, auto a){ gem_.executeCmdJoin(c, a); };
    commands_["/leave"]       = [this](auto c, auto a){ gem_.executeCmdLeave(c); };
    commands_["/close"]       = [this](auto c, auto a){ gem_.executeCmdLeave(c); };
    commands_["/list"]        = [this](auto c, auto a){ gem_.executeCmdList(c); };
    commands_["/start"]       = [this](auto c, auto a){ gem_.executeCmdStart(c); };
    commands_["/restart"]     = [this](auto c, auto a){ gem_.executeCmdRestart(c); };
    commands_["/game"]        = [this](auto c, auto a){ gem_.executeCmdGame(c); };
    commands_["/gamehelp"]    = [this](auto c, auto a){ gem_.executeCmdGameHelp(c); };
    commands_["/mute"]        = [this](auto c, auto a){ gem_.executeCmdMute(c, a); };
    // Debug commands
    commands_["/debuglist"]   = [this](auto c, auto a){ gem_.executeCmdDebugList(c); };
    commands_["/debuglobby"]  = [this](auto c, auto a){ gem_.executeCmdDebugLobby(c); };
    commands_["/debuggame"]   = [this](auto c, auto a){ gem_.executeCmdDebugGame(c); };
    commands_["/debugcreate"] = [this](auto c, auto a){ gem_.executeCmdDebugCreate(c); };
    commands_["/debugadd"]   = [this](auto c, auto a){ gem_.executeCmdDebugAdd(c); };
}


bool CommandRouter::route(networking::Connection c, const std::string& cmd, const std::string& args) {
    auto it = commands_.find(cmd);
    if (it != commands_.end()) {
        it->second(c, args);
        return true;
    }
    /*
	Game Specific Commands:
    1. User types /Move
	2. CommandRouter sees unknown slash-command
	3. Send move string → executeCmdGameAction()
	4. GameEngine::applyMove(move)
	5. RuleExecuter + GameState do the stuff
	6. GameOutput (public/private lines)
	7. GEM delivers output to correct users and tell them to use a valid move
    */
    if (!cmd.empty() && cmd[0] == '/') { // check against game-specific commands/actions
        	std::string move = cmd.substr(1);
	        gem_.executeCmdGameAction(c, move);
    	    return true;
    }
    return false;
}