#pragma once
#include <filesystem>
#include <memory>
#include <string>
#include <vector>
#include "GameSpecification.h"

// Reads and checks one game file, either .json or .game.
// Throws std::runtime_error that explains what is wrong with it.
GameSpecification loadGame(const std::filesystem::path& file);

// The games this server offers
class GameCatalog {
public:
    struct Entry {
        std::string file; // the file's name, which identifies the game
        std::shared_ptr<const GameSpecification> spec;
    };

    // Loads every game in a folder, or only the named ones, in that order. A game that can't be
    // read is left out, and its problem is added to problems().
    void load(const std::filesystem::path& folder, const std::vector<std::string>& only = {});
    void add(std::string file, GameSpecification spec);

    const std::vector<Entry>& games() const { return games_; }
    const std::vector<std::string>& problems() const { return problems_; }
    const Entry* find(const std::string& file) const;

private:
    std::vector<Entry> games_;
    std::vector<std::string> problems_;
};
