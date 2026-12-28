#pragma once
#include <random>
#include "FuzzServer.h"
#include "GameSpecification.h"
#include "SpecificationTools.h"

// Plays a game that was read from an input: three phones, a text client and someone in the audience
// answer, leave, come back and let time pass. What they do follows from the input, so a failure can
// be repeated.
inline void playGame(GameSpecification spec, std::string_view input) {
    using nlohmann::json;
    std::mt19937 random(static_cast<unsigned>(std::hash<std::string_view>{}(input)));
    auto below = [&](unsigned n) { return static_cast<int>(random() % n); };

    json settings = json::object();
    for (const auto& [name, setting] : spec.setupConfigs) {
        if (std::holds_alternative<QuestionAnswerConfig>(setting)) settings[name] = R"([{"question": "1+1?", "answer": "2"}])";
        if (std::holds_alternative<MultipleChoiceConfig>(setting)) settings[name] = R"([{"question": "1+1?", "choices": ["1", "2"], "answer": "2"}])";
        if (std::holds_alternative<JsonConfig>(setting)) settings[name] = R"({"a": [1, 2.5, "x"]})";
        if (std::holds_alternative<StringConfig>(setting)) settings[name] = "text";
        if (auto* c = std::get_if<IntegerConfig>(&setting); c && !c->defaultValue) settings[name] = std::to_string(c->hasRange() ? c->rangeMin : 2);
        if (auto* c = std::get_if<BooleanConfig>(&setting); c && !c->defaultValue) settings[name] = "yes";
        if (auto* c = std::get_if<EnumConfig>(&setting); c && !c->choiceOrder.empty()) settings[name] = c->choiceOrder.front();
    }
    const int most = std::min(spec.player_range.second, 4);

    GameCatalog catalog;
    catalog.add("Game", std::move(spec));
    FuzzServer server(std::move(catalog));

    constexpr int OWNER = 1, TEXT = 4, WATCHER = 5;
    const char* const names[] = {"", "Olive", "Ann", "Bob", "Cy", "Dee"};
    for (int person = OWNER; person <= WATCHER; ++person) {
        server.connect(person);
        if (person == TEXT) { server.say(person, names[person]); continue; }
        server.send(person, {{"type", "hello"}});
        server.send(person, {{"type", "name"}, {"name", names[person]}});
    }
    server.send(OWNER, {{"type", "create"}, {"game", "Game"}, {"maxPlayers", most}, {"public", true}, {"settings", settings}});
    if (server.code.empty()) return;
    const std::string code = server.code;
    for (int person : {OWNER, 2, 3}) server.send(person, {{"type", "join"}, {"code", code}, {"role", "player"}});
    server.say(TEXT, "/join " + code);
    server.say(TEXT, "1");
    server.send(WATCHER, {{"type", "join"}, {"code", code}, {"role", "audience"}});
    server.send(OWNER, {{"type", "start"}});

    auto* session = server.gem.findSession(code);
    for (int step = 0; step < 40; ++step) {
        session = server.gem.findSession(code);
        if (!session || session->state() != GameSession::State::Playing) break;
        const int person = OWNER + below(WATCHER);
        switch (below(12)) {
            case 0: server.wait(1); break;
            case 1: server.wait(5 + below(100)); break;
            case 2: if (below(4) == 0) { server.disconnect(person); server.wait(61); } break;
            case 3: if (below(3) == 0) server.send(person, {{"type", "leave"}}); break;
            case 4: server.say(TEXT, "/game"); server.say(TEXT, "/answer word"); break;
            case 5: server.say(TEXT, "/1"); break;
            default: {
                if (!server.prompts.contains(person)) { server.wait(0); break; }
                const json prompt = server.prompts[person];
                std::string answer = "word";
                if (prompt.contains("choices")) answer = prompt["choices"][random() % prompt["choices"].size()].get<std::string>();
                if (prompt.contains("min")) answer = std::to_string(below(2) ? prompt["min"].get<int>() : prompt["max"].get<int>());
                server.send(person, {{"type", "answer"}, {"id", prompt["id"]}, {"value", answer}});
            }
        }
    }
    server.send(OWNER, {{"type", "restart"}});
    server.send(OWNER, {{"type", "leave"}});
}
