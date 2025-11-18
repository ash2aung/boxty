#include "CommandRouter.h"
#include "IOManager.h"
#include "Commands.h" // for ICommand definition
#include "GameEngineManager.h"

#include <sstream>
#include <algorithm>

void CommandRouter::registerCommand(const std::string& key, CommandFn fn) {
    lambdaCommands_[key] = std::move(fn);
}

void CommandRouter::registerCommand(std::unique_ptr<ICommand> cmd) {
    objectCommands_[cmd->name()] = std::move(cmd);
}

bool CommandRouter::routeCommand(IOManager& io, networking::Connection c, const std::string& text) {
    std::istringstream iss(text);
    std::string cmd;
    iss >> cmd;
    std::transform(cmd.begin(), cmd.end(), cmd.begin(), ::tolower);
    std::string args;
    std::getline(iss, args);
    // Try lambda commands first
    if (auto it = lambdaCommands_.find(cmd); it != lambdaCommands_.end()) {
        it->second(io, c, args);
        return true;
    }
    // Then try object commands
    if (auto it = objectCommands_.find(cmd); it != objectCommands_.end()) {
        it->second->execute(io, c, args);
        return true;
    }

    // GameEngine Commands
    auto& gem = io.getGameEngineManager();
    auto sessionCode = gem.sessionOf(c);
    auto* session = gem.getSession(sessionCode);
    if (session) {
        GameOutput out;
        User* u = gem.getUser(c);
        auto* engine = gem.getEngine(sessionCode);
        if (u && engine && engine->tryApplyCommand(cmd.substr(1), u->getName(), out)) {
            gem.dispatchGameOutput(sessionCode, out, io);
            return true;
        }
    }
    // Unknown command
    io.sendServerMessage(c, "[ERROR] Unknown command. Type /help for available commands.");
    return true;
}