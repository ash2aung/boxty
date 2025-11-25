#pragma once
#include <string>
#include <vector>
#include <unordered_map>

struct GameOutput {
    std::vector<std::string> publicLines;
};

struct FakePlayer {
    std::string name;
    std::unordered_map<std::string, std::string> attrs;
};

struct Scores {
    std::vector<std::string> keys;
};

void ExecuteScoreRule(
    const std::vector<FakePlayer>& players,
    const Scores& rule,
    GameOutput& out);
