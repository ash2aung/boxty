#include "CommandRouter.h"
#include "IOManager.h"
#include <iostream>
#include <algorithm>

void CommandRouter::registerCommand(std::unique_ptr<ICommand> cmd) {
    commands_[cmd->name()] = std::move(cmd);
}

// parses the first command and naturalizes it to avoid capitilation conflicts
bool CommandRouter::dispatch(IOManager& io, networking::Connection c, const std::string& text) {
    if (text.empty() || text[0] != '/')
        return false;

    std::istringstream iss(text);
    std::string cmd;
    iss >> cmd; // e.g. "/help"

    std::transform(cmd.begin(), cmd.end(), cmd.begin(),
       [](unsigned char c) {return std::tolower(c); });

    std::string args;
    std::getline(iss, args);
    args.erase(0, args.find_first_not_of(" \t"));

    auto it = commands_.find(cmd);
    if (it != commands_.end()) {
        it->second->execute(io, c, args);
        return true;
    }

    io.queueMessage(c, IOManager::Channel::Server, "Unknown command: " + cmd);
    return true;
}
