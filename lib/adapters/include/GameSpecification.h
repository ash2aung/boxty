#pragma once
#include <climits>
#include <optional>
#include <string>
#include <unordered_map>
#include <utility>
#include <variant>
#include <vector>
#include "RuleStructure.hpp"
#include "ValueType.h"

// Base configuration item: one thing the owner sets when creating a game
struct ConfigItem {
    std::string kind;
    std::string prompt;
};

struct IntegerConfig : ConfigItem {
    int rangeMin = INT_MIN;
    int rangeMax = INT_MAX;
    std::optional<int> defaultValue;

    IntegerConfig() { kind = "integer"; }
    bool hasRange() const { return rangeMin != INT_MIN || rangeMax != INT_MAX; }
};

struct BooleanConfig : ConfigItem {
    std::optional<bool> defaultValue;

    BooleanConfig() { kind = "boolean"; }
};

struct StringConfig : ConfigItem {
    std::optional<std::string> defaultValue;

    StringConfig() { kind = "string"; }
};

struct EnumConfig : ConfigItem {
    std::unordered_map<std::string, std::string> choices; // key -> description
    std::vector<std::string> choiceOrder;                 // keys as they appeared in the file
    std::optional<std::string> defaultValue;

    EnumConfig() { kind = "enum"; }
};

// The owner uploads a JSON list of { "question", "answer" }
struct QuestionAnswerConfig : ConfigItem {
    QuestionAnswerConfig() { kind = "question-answer"; }
};

// The owner uploads a JSON list of { "question", "choices", "answer" }
struct MultipleChoiceConfig : ConfigItem {
    MultipleChoiceConfig() { kind = "multiple-choice"; }
};

// The owner uploads any JSON
struct JsonConfig : ConfigItem {
    JsonConfig() { kind = "json"; }
};

// Variant to hold any configuration type
using ConfigVariant = std::variant<
    IntegerConfig,
    BooleanConfig,
    StringConfig,
    EnumConfig,
    QuestionAnswerConfig,
    MultipleChoiceConfig,
    JsonConfig
>;

// One game, whichever kind of file it came from
struct GameSpecification{
    std::string name;
    std::pair<int, int> player_range{0, 0};
    bool audience = false;
    ValueTypeWrapper variables{ValueType(ValueMap{})};
    ValueTypeWrapper constants{ValueType(ValueMap{})};
    ValueTypeWrapper perPlayer{ValueType(ValueMap{})};
    ValueTypeWrapper perAudience{ValueType(ValueMap{})};
    // maps config name to its definition
    std::unordered_map<std::string, ConfigVariant> setupConfigs;
    // preserves the order of keys as they appeared in the file
    std::vector<std::string> setupConfigOrder;
    std::vector<RuleStructure> rules;
};
