#pragma once
#include <string>
#include <string_view>
#include <nlohmann/json_fwd.hpp>
#include "GameSpecification.h"

// True when JSON has more lists and objects inside each other than any game needs. Reading or writing
// a value takes stack for every level, so text from outside is checked before anything else.
bool isNestedTooDeeply(std::string_view json);

// Reads a game written as JSON and builds its GameSpecification.
// Throws std::runtime_error that says which part of the file is wrong.
GameSpecification readJsonSpecification(const std::string& text);

// Turns any JSON into a game value. Objects become maps and arrays become lists.
ValueTypeWrapper valueFromJson(const nlohmann::json& json);

// Reads what an owner uploads for a question-answer, multiple-choice or json setting, and checks
// that it has the right shape. Throws std::runtime_error when it doesn't.
ValueTypeWrapper readUpload(const ConfigVariant& setting, const std::string& text);
