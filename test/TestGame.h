#pragma once
#include <gtest/gtest.h>
#include <string>
#include <vector>
#include "GameEngine.h"
#include "GameSpecification.h"
#include "JsonSpecification.h"
#include "SpecificationTools.h"

// A game whose rules are written in the test, with a clock that the test moves
class TestGame {
public:
    explicit TestGame(const std::string& rules, std::vector<std::string> players = {"Ann", "Bob"},
                      std::vector<std::string> audience = {}, const std::string& setup = "{}",
                      const GameEngine::Settings& settings = {})
        : engine(readRules(rules, setup), settings) {
        for (const auto& name : players) engine.addPlayer(name);
        for (const auto& name : audience) engine.addAudience(name);
        engine.start(time);
        collect();
    }

    static std::shared_ptr<const GameSpecification> readRules(const std::string& rules, const std::string& setup = "{}") {
        auto spec = readJsonSpecification(R"({
            "configuration": {"name": "Test", "player count": {"min": 0, "max": 8}, "audience": true, "setup": )" + setup + R"(},
            "constants": {
                "cards": ["C1", "C2", "C3", "C4", "C5"],
                "animals": [{"name": "Dog", "legs": 4}, {"name": "Bird", "legs": 2}]
            },
            "variables": {"list": [], "n": 0, "votes": {}, "late": false, "deck": ["D1", "D2", "D3", "D4", "D5"], "text": ""},
            "per-player": {"score": 0, "hand": []},
            "per-audience": {},
            "rules": )" + rules + "}");
        checkSpecification(spec);
        return std::make_shared<const GameSpecification>(std::move(spec));
    }

    void wait(double seconds) {
        time += std::chrono::milliseconds(static_cast<int>(seconds * 1000));
        engine.tick(time);
        collect();
    }

    // Returns what was wrong with the answer, or "" when it was accepted
    std::string answer(const std::string& name, const std::string& text) {
        const auto problem = engine.answer(name, text);
        engine.tick(time);
        collect();
        return problem.value_or("");
    }

    // The value of an expression in the game as it is now
    std::string value(const std::string& expression);

    int openQuestions(const std::string& name) const { return static_cast<int>(engine.openPrompts(name).size()); }

    GameEngine engine;
    TimePoint time{std::chrono::hours(1)};
    std::vector<std::string> messages; // "everyone: hello", "screen: hello" or "Ann: hello"
    std::vector<GameScores> scores;
    std::vector<GamePrompt> prompts;
    std::optional<std::string> over;   // the error, or "" when the game ended normally

private:
    void collect() {
        for (const auto& event : engine.takeOutput().events) {
            if (auto* m = std::get_if<GameMessage>(&event)) {
                const std::string to = m->to == GameMessage::To::Everyone ? "everyone"
                    : m->to == GameMessage::To::MainScreen ? "screen" : m->person;
                messages.push_back(to + ": " + m->text);
            }
            if (auto* s = std::get_if<GameScores>(&event)) scores.push_back(*s);
            if (auto* p = std::get_if<GamePrompt>(&event)) prompts.push_back(*p);
            if (auto* o = std::get_if<GameOver>(&event)) over = o->error;
        }
    }
};
