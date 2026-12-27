#pragma once
#include <optional>
#include <string>
#include "GameSpecification.h"

// What the two kinds of game file have in common

// The value of an expression that doesn't depend on any variable, such as the ones in `constants`
ValueTypeWrapper evaluateLiteral(const Expression& expression);

// An empty setting of the given kind: integer, boolean, string, enum, question-answer,
// multiple-choice or json. Nothing when there is no such kind.
std::optional<ConfigVariant> makeConfigItem(const std::string& kind, const std::string& prompt);

// Throws std::runtime_error when the value doesn't suit the setting
void setConfigDefault(ConfigVariant& item, const ValueTypeWrapper& value);

// Finds mistakes that would otherwise only show up in the middle of a game, such as a rule that
// uses a name the game never defines. Throws std::runtime_error that lists every one of them.
void checkSpecification(const GameSpecification& spec);
