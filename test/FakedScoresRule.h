#pragma once
#include <string>
#include <vector>
#include <unordered_map>
#include <iostream>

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


static void PrintScoreOutput(const GameOutput& out) {
    std::cout << "\n---------------- DEBUGGING VIEW ----------------\n";
    for (const auto& line : out.publicLines) {
        std::cout << line << "\n";
    }
    std::cout << "-------------------------------------------------\n\n";
}
