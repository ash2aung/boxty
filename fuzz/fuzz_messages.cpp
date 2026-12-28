// Everything that people can send to the server. Each line of the input is one step:
//
//   1+            person 1 connects           1-        person 1 disconnects
//   1<text>       person 1 sends a message    1!<text>  person 1 sends a message and is gone before
//   ~5            5 seconds pass                        the server handles it
//
// People are 1 to 6. In a message $C is the newest invite code, $T2 is person 2's token, and $I is
// the id of the sender's newest question, because an input can't know any of these.
#include <sstream>
#include "FuzzServer.h"
#include "JsonSpecification.h"
#include "SpecificationTools.h"

namespace {

GameCatalog makeCatalog() {
    const char* const words = R"json({
        "configuration": {"name": "Words", "player count": {"min": 1, "max": 3}, "audience": true, "setup": {"Rounds": 1}},
        "constants": {}, "variables": {"votes": {}}, "per-player": {"score": 0}, "per-audience": {},
        "rules": [{"rule": "foreach", "list": "configuration.Rounds.upfrom(1)", "element": "round", "rules": [
            {"rule": "parallelfor", "list": "players", "element": "p", "rules": [
                {"rule": "input-text", "to": "p", "prompt": "A word?", "result": "p.word", "timeout": 100}]},
            {"rule": "message", "to": "all", "value": "Words: {players.word}"},
            {"rule": "input-vote", "to": ["players", "audience"], "prompt": "Best?", "choices": "players.name",
             "result": "votes", "timeout": 20}]},
            {"rule": "scores", "score": "score", "ascending": false}]})json";
    const char* const quiz = R"json({
        "configuration": {"name": "Quiz", "player count": {"min": 2, "max": 4}, "audience": false, "setup": {
            "Pack": {"kind": "json", "prompt": "Upload"}, "Title": {"kind": "string", "prompt": "Title"},
            "Mode": {"kind": "enum", "prompt": "Mode", "choices": {"easy": "Slow", "hard": "Quick"}, "default": "easy"},
            "Fast": true}},
        "constants": {}, "variables": {}, "per-player": {}, "per-audience": {},
        "rules": [{"rule": "global-message", "value": "{configuration.Title}: {configuration.Pack}"},
            {"rule": "parallelfor", "list": "players", "element": "p", "rules": [
                {"rule": "input-range", "to": "p", "prompt": "1 to 9?", "range": {"min": 1, "max": 9}, "result": "p.n"}]}]})json";
    GameCatalog catalog;
    for (const auto& [file, text] : {std::pair{"Words", words}, std::pair{"Quiz", quiz}}) {
        auto spec = readJsonSpecification(text);
        checkSpecification(spec);
        catalog.add(file, std::move(spec));
    }
    return catalog;
}

std::string fillIn(const FuzzServer& server, int person, const std::string& line) {
    std::string out;
    for (size_t i = 0; i < line.size(); ++i) {
        const char next = line[i] == '$' && i + 1 < line.size() ? line[i + 1] : '\0';
        if (next == 'C') {
            out += server.code;
            ++i;
        } else if (next == 'I') {
            const auto prompt = server.prompts.find(person);
            out += prompt == server.prompts.end() ? "0" : prompt->second["id"].dump();
            ++i;
        } else if (next == 'T' && i + 2 < line.size()) {
            const auto token = server.tokens.find(line[i + 2] - '0');
            if (token != server.tokens.end()) out += token->second;
            i += 2;
        } else {
            out += line[i];
        }
    }
    return out;
}

} // namespace

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
    static const GameCatalog catalog = makeCatalog();
    FuzzServer server(catalog);
    std::istringstream lines(std::string(reinterpret_cast<const char*>(data), size));
    int steps = 0;
    for (std::string line; std::getline(lines, line) && steps < 200; ++steps) {
        if (line.empty()) continue;
        if (line[0] == '~') { server.wait(std::atoi(line.substr(1, 3).c_str())); continue; }
        const int person = line[0] - '0';
        if (person < 1 || person > 6) continue;
        std::string text = line.substr(1);
        if (text == "+") { server.connect(person); continue; }
        if (text == "-") { server.disconnect(person); continue; }
        if (!server.isConnected(person)) continue;
        const bool isLast = text.starts_with('!');
        text = fillIn(server, person, isLast ? text.substr(1) : text);
        if (isLast) server.disconnect(person);
        server.say(person, text);
    }
    return 0;
}
