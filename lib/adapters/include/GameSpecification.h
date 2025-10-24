#pragma once
#include <variant>
#include <unordered_map>
#include <vector>
#include <functional>
#include <string>
#include <vector>
#include <optional>
#include <memory>
#include <boost/variant2/variant.hpp>
#include <boost/variant/recursive_wrapper.hpp>

struct VariableValue;
using VariableValueType = std::variant<
    int,
    double,
    bool,
    std::string,
    std::vector<std::string>,
    std::vector<std::shared_ptr<VariableValue>>,
    std::unordered_map<std::string, std::shared_ptr<VariableValue>>,
    std::unordered_map<std::string, std::string>
>;

struct VariableValue {
    std::unordered_map<std::string, VariableValueType> value;
};

struct Value;
struct ValueTypeWrapper;

using ValueType = boost::variant2::variant<
    int,
    double,
    bool,
    std::string,
    std::vector<std::string>,
    std::unordered_map<std::string, std::string>,
    std::vector<boost::recursive_wrapper<ValueTypeWrapper>>,
    std::unordered_map<std::string, boost::recursive_wrapper<ValueTypeWrapper>>
>;

struct ValueTypeWrapper{

    ValueType value;
    // std::shared_ptr<ValueTypeWrapper> operator[](int index);
    ValueTypeWrapper& operator[](int index);
    ValueTypeWrapper& operator[](std::string key);
    ValueTypeWrapper& operator=(ValueType other_value);
    operator std::string();
    ValueTypeWrapper() = default;
    ValueTypeWrapper(ValueType value);
};

// Base configuration item
struct ConfigItem {
    std::string kind;
    std::string prompt;
    
    virtual ~ConfigItem() = default;
};

struct IntegerConfig : ConfigItem {
    int rangeMin = 0;
    int rangeMax = 0;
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

struct GameSpecification{
    GameSpecification();
    
    std::string name;
    std::pair<int, int> num_rounds;
    std::pair<int, int> player_range;
    bool audience;
    bool public_voting;
    
    VariableValue variables;
    ValueTypeWrapper constants;
    
    // maps config name to its definition
    std::unordered_map<std::string, ConfigVariant> setupConfigs;
};