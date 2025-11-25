#include "CommandRouter.h"
#include "Lobby.h"
#include "GameEngineManager.h"
#include <algorithm>
#include <sstream>



CommandRouter::CommandRouter(Lobby& lobby, GameEngineManager& gem)
    : lobby_(lobby), gem_(gem) {}

bool CommandRouter::route(
    networking::Connection c,
    const std::string& cmd,
    const std::string& args) {
    if (lobby_.isRenaming(c)) { // user is in the process of renaming
        lobby_.executeCmdName(c, args);
        return true;
    }
    if (gem_.isCreating(c)) { // user is in the process of creating
        gem_.executeCmdCreate(c, args);
        return true;
    }
    if (gem_.isJoining(c)) { // user is in the process of joining
        gem_.executeCmdJoin(c, args);
        return true;
    }
    // ----- LOBBY Commands -----
    if (cmd == "/help") {
        lobby_.executeCmdHelp(c);
        return true;
    }
    if (cmd == "/name") {
        lobby_.executeCmdName(c, args);
        return true;
    }
    if (cmd == "/who") {
        lobby_.executeCmdWho(c);
        return true;
    }
    // ----- GEM Commands -----
    if (cmd == "/create") {
        gem_.executeCmdCreate(c, args);
        return true;
    }
    if (cmd == "/join") {
        gem_.executeCmdJoin(c, args);
        return true;
    }
    if (cmd == "/leave" || cmd == "/close") {
        gem_.executeCmdLeave(c);
        return true;
    }
    if (cmd == "/list") {
        gem_.executeCmdList(c);
        return true;
    }
    if (cmd == "/start") {
        gem_.executeCmdStart(c);
        return true;
    }
    if (cmd == "/restart") {
        gem_.executeCmdRestart(c);
        return true;
    }
    if (cmd == "/game") {
        gem_.executeCmdGame(c);
        return true;
    }
    if (cmd == "/mute") {
        gem_.executeCmdMute(c, args);
        return true;
    }
    // TODO Remove before final submission
    if (cmd == "/debuglist") {
        gem_.executeCmdDebugList(c);
        return true;
    }
    if (cmd == "/debugLobby") {
        gem_.executeCmdDebugLobby(c);
        return true;
    }
    if (cmd == "/debuggame") {
        gem_.executeCmdDebugGame(c);
        return true;
    }
    if (cmd == "/debugcreate") {
        gem_.executeCmdDebugCreate(c);
        return true;
    }
    if (!cmd.empty() && cmd[0] == '/') {
        	std::string move = cmd.substr(1);
	        gem_.executeCmdGameAction(c, move);
    	    return true;
    }
    return false;
}