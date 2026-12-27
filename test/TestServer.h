#pragma once
#include <map>
#include <string>
#include <vector>
#include <nlohmann/json.hpp>
#include "CommandRouter.h"
#include "GameEngineManager.h"
#include "Lobby.h"
#include "TestGame.h"
#include "WebCommands.h"

// The whole server except for the network. People are numbers instead of connections.
class TestServer {
public:
    TestServer() : gem(makeCatalog()), router(lobby, gem), web(lobby, gem, {"http://10.0.0.1:4002"}) {
        lobby.setGameEngineManager(&gem);
        lobby.setCommandRouter(&router);
        lobby.setWebCommands(&web);
        gem.update(time);
    }

    static networking::Connection connection(int person) { return {static_cast<uintptr_t>(person)}; }

    void connect(int person) { lobby.onConnect(connection(person)); collect(); }
    void disconnect(int person) { lobby.onDisconnect(connection(person)); collect(); }

    // Sends one line, and returns everything that this person got back
    std::string say(int person, const std::string& text) {
        inbox[person].clear();
        lobby.onMessage(connection(person), text);
        collect();
        return read(person);
    }

    void wait(double seconds) {
        time += std::chrono::milliseconds(static_cast<int>(seconds * 1000));
        gem.update(time);
        collect();
    }

    // Everything a person got since the last read
    std::string read(int person) {
        std::string all;
        for (const auto& line : std::exchange(inbox[person], {})) all += line + "\n";
        return all;
    }

    void joinServer(int person, const std::string& name) {
        connect(person);
        say(person, name);
    }

    // Creates a private session of the test game and returns its invite code
    std::string createSession(int owner, int maxPlayers = 2) {
        for (const auto& line : {std::string("/create"), std::string("1"), std::to_string(maxPlayers), std::string("")}) say(owner, line);
        say(owner, "private");
        return gem.sessionOf(connection(owner))->code();
    }

    nlohmann::json lastFrame(int person, const std::string& type) {
        nlohmann::json found;
        for (const auto& line : inbox[person]) {
            const auto frame = nlohmann::json::parse(line, nullptr, false);
            if (frame.is_object() && frame.value("type", "") == type) found = frame;
        }
        return found;
    }

    void sendFrame(int person, const nlohmann::json& frame) {
        inbox[person].clear();
        lobby.onMessage(connection(person), frame.dump());
        collect();
    }

    Lobby lobby;
    GameEngineManager gem;
    CommandRouter router;
    WebCommands web;
    TimePoint time = GameClock::now();
    std::map<int, std::vector<std::string>> inbox;

private:
    void collect() {
        std::deque<networking::Message> out;
        lobby.exportPendingMessages(out);
        for (auto& message : out) inbox[static_cast<int>(message.connection.id)].push_back(message.text);
    }

    // Asks every player for a word, and shows the words on the main screen
    static GameCatalog makeCatalog() {
        const std::string text = R"({
            "configuration": {"name": "Words", "player count": {"min": 1, "max": 3}, "audience": true, "setup": {"Rounds": 1}},
            "constants": {}, "variables": {}, "per-player": {"score": 0}, "per-audience": {},
            "rules": [{"rule": "foreach", "list": "configuration.Rounds.upfrom(1) ", "element": "round", "rules": [
                {"rule": "global-message", "value": "Round {round}"},
                {"rule": "parallelfor", "list": "players", "element": "p", "rules": [
                    {"rule": "input-text", "to": "p", "prompt": "A word?", "result": "p.word", "timeout": 100}]},
                {"rule": "message", "to": "all", "value": "Words: {players.word}"}]},
                {"rule": "scores", "score": "score", "ascending": false}]})";
        GameCatalog catalog;
        catalog.add("Words.json", readJsonSpecification(text));
        return catalog;
    }
};

inline ::testing::AssertionResult contains(const std::string& text, const std::string& part) {
    if (text.find(part) != std::string::npos) return ::testing::AssertionSuccess();
    return ::testing::AssertionFailure() << "'" << part << "' is not in:\n" << text;
}
