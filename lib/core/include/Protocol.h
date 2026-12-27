#pragma once
#include <string>
#include <nlohmann/json.hpp>
#include "GameCatalog.h"
#include "GameOutput.h"
#include "GameSession.h"

// How the server's news is written for each kind of client. Text clients get lines to read.
// Web clients get JSON and decide for themselves how to show it.

std::string eventAsText(const GameEvent& event);
nlohmann::json eventAsJson(const GameEvent& event);

nlohmann::json gamesAsJson(const GameCatalog& catalog);
// What a session looks like to one of the people in it
nlohmann::json sessionAsJson(const GameSession& session, const Seat& you);

// The question the owner is asked for one setting, such as "Rounds (1-20, default 3)"
std::string settingPrompt(const std::string& name, const ConfigVariant& setting);
// The value the owner typed or uploaded for a setting. Empty text means the default.
// Throws std::runtime_error when the text doesn't suit the setting.
ValueTypeWrapper settingFromText(const ConfigVariant& setting, const std::string& text);
