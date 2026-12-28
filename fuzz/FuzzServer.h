#pragma once
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <iostream>
#include <map>
#include <set>
#include <string>
#include <string_view>
#include <nlohmann/json.hpp>
#include "CommandRouter.h"
#include "GameCatalog.h"
#include "GameEngineManager.h"
#include "Lobby.h"
#include "WebCommands.h"

// Ends the program when something that must always hold does not, so that the driver sees it
inline void require(bool holds, const std::string& what) {
    if (holds) return;
    std::fprintf(stderr, "FAILURE: %s\n", what.c_str());
    std::abort();
}

// With SHOW=1 in the environment, a target prints what happens. For looking into one input.
inline void show(const std::string& who, const std::string& what) {
    static const bool wanted = std::getenv("SHOW") != nullptr;
    if (wanted) std::fprintf(stderr, "%s %s\n", who.c_str(), what.c_str());
}

// The whole server except for the network, with a check of what should be true after every step.
// Nothing here catches exceptions, so one that gets out of the lobby counts as a failure.
class FuzzServer {
public:
    explicit FuzzServer(GameCatalog catalog) : gem(std::move(catalog)), router(lobby, gem), web(lobby, gem, {"http://10.0.0.1:4002"}) {
        static const bool quiet = [] { std::cout.rdbuf(nullptr); std::cerr.rdbuf(nullptr); return true; }();
        (void)quiet;
        lobby.setGameEngineManager(&gem);
        lobby.setCommandRouter(&router);
        lobby.setWebCommands(&web);
        gem.update(time);
    }

    static networking::Connection connection(int person) { return {static_cast<uintptr_t>(person)}; }

    bool isConnected(int person) const { return connected_.contains(person); }

    void connect(int person) {
        if (!connected_.insert(person).second) return;
        lobby.onConnect(connection(person));
        collect();
    }

    void disconnect(int person) {
        if (connected_.erase(person) == 0) return;
        lobby.onDisconnect(connection(person));
        collect();
    }

    void say(int person, const std::string& text) {
        show(std::to_string(person) + " ->", text);
        lobby.onMessage(connection(person), text);
        collect();
    }

    void send(int person, const nlohmann::json& frame) {
        say(person, frame.dump(-1, ' ', false, nlohmann::json::error_handler_t::replace));
    }

    void wait(int seconds) {
        time += std::chrono::seconds(seconds);
        gem.update(time);
        collect();
    }

    Lobby lobby;
    GameEngineManager gem;
    CommandRouter router;
    WebCommands web;
    TimePoint time{std::chrono::hours(1)};

    std::string code;                          // of the newest session
    std::map<int, std::string> tokens;         // the newest one of each person
    std::map<int, nlohmann::json> prompts;     // the newest question of each person

private:
    std::set<int> connected_;
    std::set<std::string> codes_;

    void collect() {
        std::deque<networking::Message> out;
        lobby.exportPendingMessages(out);
        for (const auto& message : out) {
            const int person = static_cast<int>(message.connection.id);
            show(std::to_string(person) + " <-", message.text);
            if (!lobby.isWebClient(message.connection) || !message.text.starts_with('{')) continue;
            const auto frame = nlohmann::json::parse(message.text, nullptr, false);
            require(frame.is_object(), "a web client got a message that isn't JSON");
            const std::string type = frame.value("type", "");
            if (type == "prompt") prompts[person] = frame;
            if (type == "session") {
                code = frame["code"];
                codes_.insert(code);
                tokens[person] = frame["you"]["token"];
            }
        }
        check();
    }

    void check() {
        for (int person : connected_) {
            if (auto* session = gem.sessionOf(connection(person))) {
                codes_.insert(session->code());
                require(session->find(connection(person)), "someone is in a session without a seat");
            }
        }
        for (const auto& code : codes_) {
            auto* session = gem.findSession(code);
            if (!session) continue;
            for (const auto& seat : session->seats()) {
                require(!seat.name.empty(), "a seat has no name");
                if (!seat.connection) continue;
                require(connected_.contains(static_cast<int>(seat.connection->id)), "a seat belongs to a connection that is gone");
                require(gem.sessionOf(*seat.connection) == session, "a connection has a seat in a session it isn't in");
            }
        }
    }
};
