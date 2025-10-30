#pragma once

#include <string>
#include <unordered_map>
#include <memory>
#include <sstream>
#include "IOManager.h"
#include "Commands.h"

// -----------------------------------------------------------------------------
// ICommand Interface
// -----------------------------------------------------------------------------
class CommandRouter {
public:
    void registerCommand(std::unique_ptr<ICommand> cmd);

    static CommandRouter& global() {
        static CommandRouter instance;
        return instance;
    }

    bool dispatch(IOManager& io, networking::Connection c, const std::string& text);

private:
    std::unordered_map<std::string, std::unique_ptr<ICommand>> commands_;
};

