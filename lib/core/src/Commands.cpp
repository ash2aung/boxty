#include "Commands.h"
#include "CommandRouter.h"
#include "Lobby.h"
#include "GameEngineManager.h"
#include "IOManager.h"
#include <iostream>

void RegisterAllCommands(CommandRouter& router) {
// ----------------------------------------------------------------------------
// Lobby Oriented Commands
// ----------------------------------------------------------------------------
    router.registerCommand(
        "/help",
        [](IOManager& io, networking::Connection c, const std::string& args) {
            io.getLobby().executeCmdHelp(io, c, args);
        });

    router.registerCommand(
        "/name",
        [](IOManager& io, networking::Connection c, const std::string& args) {
            io.getLobby().executeCmdName(io, c, args);
        });

    router.registerCommand(
        "/who",
        [](IOManager& io, networking::Connection c, const std::string& args) {
            io.getLobby().executeCmdWho(io, c, args);
        });

    router.registerCommand(
    "/lobby",
    [](IOManager& io, networking::Connection c, const std::string& args) {
        io.getLobby().executeCmdLobbyChat(io, c, args);
    });

// ----------------------------------------------------------------------------
// GameEngineManager Oriented Commands
// ----------------------------------------------------------------------------
    router.registerCommand(
        "/list",
        [](IOManager& io, networking::Connection c, const std::string& args) {
            io.getGameEngineManager().executeCmdList(io, c, args);
        });

    router.registerCommand(
        "/create",
        [](IOManager& io, networking::Connection c, const std::string& args) {
            io.getGameEngineManager().executeCmdCreate(io, c, args);
        });

    router.registerCommand(
        "/join",
        [](IOManager& io, networking::Connection c, const std::string& args) {
            io.getGameEngineManager().executeCmdJoin(io, c, args);
        });

    router.registerCommand(
        "/leave",
        [](IOManager& io, networking::Connection c, const std::string& args) {
            io.getGameEngineManager().executeCmdLeave(io, c, args);
        });

    router.registerCommand(
        "/close",
        [](IOManager& io, networking::Connection c, const std::string& args) {
            io.getGameEngineManager().executeCmdClose(io, c, args);
    });

    router.registerCommand(
        "/start",
        [](IOManager& io, networking::Connection c, const std::string& args) {
            io.getGameEngineManager().executeCmdStart(io, c, args);
        });


    router.registerCommand(
        "/game", [&](IOManager& io, networking::Connection c, const std::string& args) {
            io.getGameEngineManager().executeCmdGame(io, c, args);
        });


    router.registerCommand(
        "/mute",
        [](IOManager& io, networking::Connection c, const std::string& args) {
            io.getGameEngineManager().executeCmdMute(io, c, args);
        });

    // TODO Remove before Final
    // '/debug'
    router.registerCommand(
        "/debug",
        [](IOManager& io, networking::Connection c, const std::string& args) {
            io.getGameEngineManager().executeCmdDebug(io, c, args);
        });

    std::cout << "Command registration complete.\n";
}