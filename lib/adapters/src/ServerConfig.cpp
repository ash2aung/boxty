#include "ServerConfig.h"
#include <fstream>
#include <stdexcept>
#include <nlohmann/json.hpp>

using nlohmann::json;

ServerConfig readServerConfig(const std::filesystem::path& file) {
    std::ifstream input{file};
    if (!input) throw std::runtime_error("Can't open " + file.string());

    ServerConfig config;
    try {
        const json root = json::parse(input);
        if (!root.is_object()) throw std::runtime_error("it should be a JSON object");
        for (const auto& [key, _] : root.items()) {
            if (key != "port" && key != "page" && key != "games") throw std::runtime_error("there is no setting named \"" + key + "\"");
        }
        const json games = root.value("games", json::object());
        const int port = root.value("port", static_cast<int>(config.port));
        if (port < 1 || port > 65535) throw std::runtime_error("\"port\" should be from 1 to 65535");
        config.port = static_cast<unsigned short>(port);

        const auto base = std::filesystem::absolute(file).parent_path();
        config.page = base / root.value("page", config.page.string());
        config.gamesFolder = base / games.value("folder", config.gamesFolder.string());
        config.gameFiles = games.value("files", config.gameFiles);
    } catch (const std::exception& e) {
        throw std::runtime_error(file.string() + ": " + e.what());
    }
    return config;
}
