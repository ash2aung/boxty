#include "CommandRouter.h"
#include "Lobby.h"
#include "GameEngineManager.h"
#include <algorithm>
#include <cctype>

CommandRouter::CommandRouter(Lobby& lobby, GameEngineManager& gem) : gem_(gem) {
    // Lobby commands
    commands_["/help"]    = [&](auto c, auto&) { lobby.executeCmdHelp(c); };
    commands_["/name"]    = [&](auto c, auto& args) { lobby.executeCmdName(c, args); };
    commands_["/who"]     = [&](auto c, auto&) { lobby.executeCmdWho(c); };
    commands_["/lobby"]   = [&](auto c, auto& args) { lobby.executeCmdLobbyChat(c, args); };
    // GEM commands
    commands_["/create"]  = [&](auto c, auto&) { gem.executeCmdCreate(c); };
    commands_["/join"]    = [&](auto c, auto& args) { gem.executeCmdJoin(c, args); };
    commands_["/leave"]   = [&](auto c, auto&) { gem.executeCmdLeave(c); };
    commands_["/close"]   = [&](auto c, auto&) { gem.executeCmdClose(c); };
    commands_["/list"]    = [&](auto c, auto&) { gem.executeCmdList(c); };
    commands_["/start"]   = [&](auto c, auto&) { gem.executeCmdStart(c); };
    commands_["/restart"] = [&](auto c, auto&) { gem.executeCmdRestart(c); };
    commands_["/game"]    = [&](auto c, auto&) { gem.executeCmdGame(c); };
    commands_["/mute"]    = [&](auto c, auto& args) { gem.executeCmdMute(c, args); };
    commands_["/answer"]  = [&](auto c, auto& args) { gem.executeCmdAnswer(c, args); };
}

void CommandRouter::route(networking::Connection c, const std::string& cmd, const std::string& args) {
    std::string name = cmd;
    std::transform(name.begin(), name.end(), name.begin(), [](unsigned char ch) { return std::tolower(ch); });
    if (auto it = commands_.find(name); it != commands_.end()) {
        it->second(c, args);
        return;
    }
    gem_.executeCmdAnswer(c, cmd.substr(1) + (args.empty() ? "" : " " + args));
}
