#pragma once
#include <functional>
#include <string>
#include <unordered_map>
#include <vector>
#include <nlohmann/json_fwd.hpp>
#include "Server.h"

class Lobby;
class GameEngineManager;

/**
What CommandRouter is for text clients, WebCommands is for web clients. Every message is a JSON
object with a "type". The README lists them all.
**/
class WebCommands {
public:
    // addresses are the places where phones on the same network can reach this server
    WebCommands(Lobby& lobby, GameEngineManager& gem, std::vector<std::string> addresses = {});

    // The first message of a web client, which sets it apart from a text client
    static bool isHello(const std::string& text);

    void handle(networking::Connection c, const std::string& text);

private:
    using Handler = std::function<void(networking::Connection, const nlohmann::json&)>;

    void send(networking::Connection c, const nlohmann::json& message);

    Lobby& lobby_;
    GameEngineManager& gem_;
    std::vector<std::string> addresses_;
    std::unordered_map<std::string, Handler> handlers_;
};
