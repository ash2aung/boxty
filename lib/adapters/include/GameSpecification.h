#pragma once
#include <variant>
#include <unordered_map>
#include <vector>
#include <functional>
#include <string>
#include <vector>
#include <optional>
#include <memory>
#include "ValueType.h"

// Base configuration item
struct ConfigItem {
    std::string kind;
    std::string prompt;
    
    virtual ~ConfigItem() = default;
};

struct IntegerConfig : ConfigItem {
    int rangeMin = 0;
    int rangeMax = 0;
    std::string prompt;
    std::optional<int> defaultValue;
    
    IntegerConfig() { kind = "integer"; }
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
    std::optional<std::string> defaultValue;
    
    EnumConfig() { kind = "enum"; }
};

struct QuestionAnswerConfig : ConfigItem {
    std::string jsonFormat; // Expected JSON structure info
    
    QuestionAnswerConfig() { kind = "question-answer"; }
};

struct MultipleChoiceConfig : ConfigItem {
    std::string jsonFormat; // Expected JSON structure info
    
    MultipleChoiceConfig() { kind = "multiple-choice"; }
};

struct JsonConfig : ConfigItem {
    std::string jsonFormat; 
    
    JsonConfig() { kind = "json"; }
};

struct RoundsConfig : ConfigItem{
    std::pair<int, int> range;

};
// Variant to hold any configuration type
using ConfigVariant = std::variant<
    IntegerConfig,
    BooleanConfig,
    StringConfig,
    EnumConfig,
    RoundsConfig,
    QuestionAnswerConfig,
    MultipleChoiceConfig,
    JsonConfig
>;

struct GameSpecification{
    GameSpecification();
    std::string name;
    std::pair<int, int> player_range;
    bool audience;
    bool public_voting;
    ValueTypeWrapper variables;
    ValueTypeWrapper constants;
    ValueTypeWrapper perPlayer;
    ValueTypeWrapper perAudience;
    // maps config name to its definition
    std::unordered_map<std::string, ConfigVariant> setupConfigs;
    // preserves the order of keys as they appeared in the file
    std::vector<std::string> setupConfigOrder;
};
