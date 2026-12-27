#pragma once
#include <filesystem>
#include <string>
#include <vector>

// How the person running the server sets it up. Every part is optional in the JSON file:
//   { "port": 4002, "page": "webchat.html", "games": { "folder": "games", "files": ["Trivia.json"] } }
// Paths are relative to the file they are written in. Without "files", every game is offered.
struct ServerConfig {
    unsigned short port = 4002;
    std::filesystem::path page = "webchat.html";
    std::filesystem::path gamesFolder = "resources/specs";
    std::vector<std::string> gameFiles;
};

// Throws std::runtime_error that explains what is wrong with the file
ServerConfig readServerConfig(const std::filesystem::path& file);
