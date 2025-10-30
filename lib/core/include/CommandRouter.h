#pragma once

#include "Commands.h"
#include "Server.h"
#include <unordered_map>
#include <memory>
#include <string>
#include <sstream>

class IOManager;
namespace networking { struct Connection; }

class CommandRouter {
public:
    void registerCommand(std::unique_ptr<ICommand> cmd);
    bool dispatch(IOManager& io, networking::Connection c, const std::string& text);

private:
    std::unordered_map<std::string, std::unique_ptr<ICommand>> commands_;
};