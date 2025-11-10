#include "CommandRouter.h"
#include "IOManager.h"
#include "Lobby.h"
#include "GameEngineManager.h"

// ============================================================================
//  LOBBY COMMANDS
// ============================================================================

class CmdHelp : public ICommand {
public:
    std::string name() const override { return "/help"; }

    void execute(IOManager& io, networking::Connection c, const std::string& args) override {
        io.getLobby().executeCmdHelp(io, c, args);
    }
};
REGISTER_COMMAND(CmdHelp);

class CmdName : public ICommand {
public:
    std::string name() const override { return "/name"; }

    void execute(IOManager& io, networking::Connection c, const std::string& args) override {
        io.getLobby().executeCmdName(io, c, args);
    }
};
REGISTER_COMMAND(CmdName);

class CmdList : public ICommand {
public:
    std::string name() const override { return "/list"; }

    void execute(IOManager& io, networking::Connection c, const std::string& args) override {
        io.getLobby().executeCmdList(io, c, args);
    }
};
REGISTER_COMMAND(CmdList);


// ============================================================================
//  GAME / SESSION COMMANDS
// ============================================================================

class CmdCreate : public ICommand {
public:
    std::string name() const override { return "/create"; }

    void execute(IOManager& io, networking::Connection c, const std::string& args) override {
        io.getGameEngineManager().executeCmdCreate(io, c, args);
    }
};
REGISTER_COMMAND(CmdCreate);

class CmdJoin : public ICommand {
public:
    std::string name() const override { return "/join"; }

    void execute(IOManager& io, networking::Connection c, const std::string& args) override {
        io.getGameEngineManager().executeCmdJoin(io, c, args);
    }
};
REGISTER_COMMAND(CmdJoin);
