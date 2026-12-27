#include "GameCatalog.h"
#include <algorithm>
#include "JsonSpecification.h"
#include "SpecificationTools.h"
#include "TreeInterpreter.h"

namespace fs = std::filesystem;

GameSpecification loadGame(const fs::path& file) {
    TreeInterpreter reader;
    const std::string path = fs::absolute(file).string();
    GameSpecification spec = file.extension() == ".json"
        ? readJsonSpecification(reader.retrieveFileContent(path))
        : reader.createSpecification(path);
    checkSpecification(spec);
    return spec;
}

void GameCatalog::load(const fs::path& folder, const std::vector<std::string>& only) {
    std::vector<fs::path> files;
    if (!only.empty()) {
        for (const auto& name : only) files.push_back(folder / name);
    } else if (fs::is_directory(folder)) {
        for (const auto& entry : fs::directory_iterator(folder)) {
            const auto type = entry.path().extension();
            if (type == ".json" || type == ".game") files.push_back(entry.path());
        }
        std::sort(files.begin(), files.end());
    } else {
        problems_.push_back("There is no folder named " + folder.string());
    }

    for (const auto& file : files) {
        try {
            add(file.filename().string(), loadGame(file));
        } catch (const std::exception& e) {
            problems_.push_back(file.filename().string() + ": " + e.what());
        }
    }
}

void GameCatalog::add(std::string file, GameSpecification spec) {
    games_.push_back({std::move(file), std::make_shared<const GameSpecification>(std::move(spec))});
}

const GameCatalog::Entry* GameCatalog::find(const std::string& file) const {
    const auto it = std::find_if(games_.begin(), games_.end(), [&](const Entry& e) { return e.file == file; });
    return it == games_.end() ? nullptr : &*it;
}
