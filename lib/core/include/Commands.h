#pragma once

#include <string>
#include <memory>

// Forward declarations
class IOManager;
class CommandRouter;
namespace networking { struct Connection; }

// ============================================================
//  ICommand Interface
// ============================================================
class ICommand {
public:
	virtual ~ICommand() = default;
	virtual std::string name() const = 0;
	virtual void execute(IOManager& io, networking::Connection c, const std::string& args) = 0;
};

// ============================================================
//  Command Registration API
// ============================================================
void RegisterAllCommands(CommandRouter& router);