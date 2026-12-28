#include "JsonSpecification.h"

#include <climits>
#include <functional>
#include <initializer_list>
#include <map>
#include <stdexcept>
#include <string_view>
#include <nlohmann/json.hpp>
#include "ExpressionParser.h"
#include "SpecificationTools.h"

// Setup order matters to the owner, so objects keep the order they have in the file
using Json = nlohmann::ordered_json;

namespace {

SharedExp share(Expression e) { return std::make_shared<Expression>(std::move(e)); }

template <typename T>
Expression wrap(T node) { return Expression(ExpressionType(std::move(node))); }

template <typename T>
RuleStructure rule(T data) { return RuleStructure{RuleStructure::Variant(std::move(data))}; }

[[noreturn]] void fail(const std::string& message) { throw std::runtime_error(message); }

// Adds where the problem is to an error from further down
template <typename F>
auto inside(const std::string& place, F f) {
    try {
        return f();
    } catch (const std::exception& e) {
        fail(place + ": " + e.what());
    }
}

template <typename AnyJson>
ValueTypeWrapper toValue(const AnyJson& json) {
    if (json.is_boolean()) return ValueTypeWrapper(json.template get<bool>());
    if (json.is_number_integer()) {
        // The largest unsigned numbers would turn into negative ones
        const bool fits = !json.is_number_unsigned() || json.template get<unsigned long long>() <= INT_MAX;
        const auto number = fits ? json.template get<long long>() : LLONG_MAX;
        if (number < INT_MIN || number > INT_MAX) fail("the number " + json.dump() + " is too large");
        return ValueTypeWrapper(static_cast<int>(number));
    }
    if (json.is_number()) return ValueTypeWrapper(json.template get<double>());
    if (json.is_string()) return ValueTypeWrapper(json.template get<std::string>());
    if (json.is_array()) {
        ValueList list;
        for (const auto& item : json) list.emplace_back(toValue(item));
        return ValueTypeWrapper(ValueType(std::move(list)));
    }
    if (json.is_object()) {
        ValueMap map;
        for (const auto& [key, item] : json.items()) map[key] = toValue(item);
        return ValueTypeWrapper(ValueType(std::move(map)));
    }
    fail("null can't be used as a value");
}

const Json& need(const Json& object, const std::string& key) {
    const auto it = object.find(key);
    if (it == object.end()) fail("\"" + key + "\" is missing");
    return *it;
}

std::string needText(const Json& object, const std::string& key) {
    const Json& value = need(object, key);
    if (!value.is_string()) fail("\"" + key + "\" should be text");
    return value.get<std::string>();
}

// Text here is code: a name, or an expression such as "winners.size == 0"
Expression expression(const Json& json) {
    if (json.is_boolean()) return wrap(Boolean{json.get<bool>()});
    if (json.is_number_integer()) return wrap(Number{static_cast<int>(toValue(json))});
    if (json.is_string()) return parseExpression(json.get<std::string>());
    fail("expected a name or an expression, but found " + json.dump());
}

// Text here is itself, with {braces} filled in
Expression literal(const Json& json) {
    if (json.is_string()) return wrap(parseTemplate(json.get<std::string>()));
    if (json.is_array()) {
        ListLiteralExpression list;
        for (const auto& item : json) list.items.push_back(share(literal(item)));
        return wrap(std::move(list));
    }
    if (json.is_object()) {
        MapLiteralExpression map;
        for (const auto& [key, item] : json.items()) map.entries.emplace_back(key, share(literal(item)));
        return wrap(std::move(map));
    }
    return expression(json);
}

// "list, list expression, or name of a list object"
Expression listExpression(const Json& json) {
    return json.is_array() ? literal(json) : expression(json);
}

Expression field(const Json& r, const std::string& key) {
    return inside("\"" + key + "\"", [&] { return expression(need(r, key)); });
}

Expression textField(const Json& r, const std::string& key) {
    return inside("\"" + key + "\"", [&] { return literal(need(r, key)); });
}

Expression listField(const Json& r, const std::string& key) {
    return inside("\"" + key + "\"", [&] { return listExpression(need(r, key)); });
}

std::string nameField(const Json& r, const std::string& key) {
    return inside("\"" + key + "\"", [&] {
        const std::string name = needText(r, key);
        parseQualifiedName(name);
        return name;
    });
}

std::optional<Expression> timeout(const Json& r) {
    if (!r.contains("timeout")) return std::nullopt;
    return field(r, "timeout");
}

Recipients recipients(const Json& r) {
    const Json& to = need(r, "to");
    if (to == "all") return Recipients{Recipients::Kind::Everyone, {}};
    if (!to.is_array()) return Recipients{Recipients::Kind::People, field(r, "to")};
    ListLiteralExpression people;
    for (const auto& person : to) people.items.push_back(share(expression(person)));
    return Recipients{Recipients::Kind::People, wrap(std::move(people))};
}

RuleStructure readRule(const Json& r);

Rules readRules(const Json& list) {
    if (list.is_object() && list.empty()) return {}; // the simplest game has "rules": {}
    if (!list.is_array()) fail("rules should be a list");
    Rules rules;
    for (size_t i = 0; i < list.size(); ++i) {
        const Json& item = list[i];
        std::string place = "rule " + std::to_string(i + 1);
        if (item.is_object() && item.contains("rule") && item["rule"].is_string()) {
            place += " (" + item["rule"].get<std::string>() + ")";
        }
        rules.push_back(inside(place, [&] { return std::make_shared<RuleStructure>(readRule(item)); }));
    }
    return rules;
}

Rules innerRules(const Json& r) { return readRules(need(r, "rules")); }

RuleStructure readTimer(const Json& r) {
    using ControlStructs::Timed;
    Timed timer{field(r, "duration"), Timed::Mode::Track, std::nullopt, innerRules(r)};
    const std::string mode = needText(r, "mode");
    if (mode == "exact") timer.mode_ = Timed::Mode::Exactly;
    else if (mode == "at most") timer.mode_ = Timed::Mode::AtMost;
    else if (mode != "track") fail("\"mode\" should be \"exact\", \"at most\" or \"track\"");
    if (r.contains("flag")) timer.flag_ = nameField(r, "flag");
    return rule(std::move(timer));
}

RuleStructure readCases(const Json& r, bool isSwitch) {
    ControlStructs::Match match;
    match.expression_ = share(isSwitch ? field(r, "value") : wrap(Boolean{true}));
    if (isSwitch && r.contains("list")) match.allowed_ = listField(r, "list");
    const Json& cases = need(r, "cases");
    if (!cases.is_array()) fail("\"cases\" should be a list");
    for (size_t i = 0; i < cases.size(); ++i) {
        inside("case " + std::to_string(i + 1), [&] {
            const Json& entry = cases[i];
            Expression guard = isSwitch ? literal(need(entry, "case")) : field(entry, "condition");
            match.candidates_.emplace_back(share(std::move(guard)), innerRules(entry));
            return 0;
        });
    }
    return rule(std::move(match));
}

RuleStructure readLoop(const Json& r) {
    const bool hasWhile = r.contains("while");
    if (hasWhile == r.contains("until")) fail("a loop needs either \"while\" or \"until\"");
    if (hasWhile) return rule(ControlStructs::Loop{share(field(r, "while")), innerRules(r)});
    return rule(ControlStructs::Loop{share(wrap(NegatedExpression{share(field(r, "until"))})), innerRules(r)});
}

RuleStructure readAdd(const Json& r) {
    const std::string target = nameField(r, "to");
    MathExpression sum{share(parseExpression(target)), share(field(r, "value")), "+"};
    return rule(AssignmentRule{parseQualifiedName(target), wrap(std::move(sum))});
}

RuleStructure readScores(const Json& r) {
    Scores scores;
    const Json& score = need(r, "score");
    if (score.is_string()) scores.keys.push_back(score.get<std::string>());
    else if (score.is_array()) for (const auto& key : score) scores.keys.push_back(key.get<std::string>());
    else fail("\"score\" should be the name of an attribute");
    if (r.contains("ascending")) {
        if (!r["ascending"].is_boolean()) fail("\"ascending\" should be true or false");
        scores.ascending = r["ascending"].get<bool>();
    }
    return rule(std::move(scores));
}

RuleStructure readRange(const Json& r) {
    const Json& range = need(r, "range");
    InputRangeRule input;
    input.player = nameField(r, "to");
    input.prompt = textField(r, "prompt");
    input.range = {static_cast<int>(toValue(need(range, "min"))), static_cast<int>(toValue(need(range, "max")))};
    if (input.range.first > input.range.second) fail("\"range\" has a \"min\" above its \"max\"");
    if (r.contains("low")) input.lowLabel = textField(r, "low");
    if (r.contains("high")) input.highLabel = textField(r, "high");
    input.targetVar = nameField(r, "result");
    input.timeout = timeout(r);
    return rule(std::move(input));
}

RuleStructure readRule(const Json& r) {
    using namespace ControlStructs;
    static const std::map<std::string, std::function<RuleStructure(const Json&)>, std::less<>> readers{
        {"foreach", [](const Json& r) { return rule(ForEach{listField(r, "list"), needText(r, "element"), innerRules(r)}); }},
        {"parallelfor", [](const Json& r) { return rule(ParallelForEach{listField(r, "list"), needText(r, "element"), innerRules(r)}); }},
        {"inparallel", [](const Json& r) { return rule(InParallel{innerRules(r)}); }},
        {"loop", readLoop},
        {"switch", [](const Json& r) { return readCases(r, true); }},
        {"when", [](const Json& r) { return readCases(r, false); }},
        {"timer", readTimer},
        {"extend", [](const Json& r) { return rule(Extend{nameField(r, "target"), listField(r, "list")}); }},
        {"reverse", [](const Json& r) { return rule(Reverse{nameField(r, "list")}); }},
        {"shuffle", [](const Json& r) { return rule(Shuffle{nameField(r, "list")}); }},
        {"sort", [](const Json& r) {
            return rule(Sort{nameField(r, "list"), r.contains("key") ? std::optional(nameField(r, "key")) : std::nullopt});
        }},
        {"deal", [](const Json& r) { return rule(Deal{field(r, "count"), nameField(r, "to"), field(r, "from")}); }},
        {"discard", [](const Json& r) { return rule(Discard{nameField(r, "from"), field(r, "count")}); }},
        {"add", readAdd},
        {"assign", [](const Json& r) { return rule(AssignmentRule{parseQualifiedName(needText(r, "to")), field(r, "value")}); }},
        {"message", [](const Json& r) { return rule(MessageRule{recipients(r), textField(r, "value")}); }},
        {"global-message", [](const Json& r) {
            return rule(MessageRule{{Recipients::Kind::MainScreen, {}}, textField(r, "value")});
        }},
        {"scores", readScores},
        {"input-choice", [](const Json& r) {
            return rule(InputChoiceRule{nameField(r, "to"), textField(r, "prompt"), listField(r, "choices"),
                                        nameField(r, "result"), timeout(r)});
        }},
        {"input-text", [](const Json& r) {
            return rule(InputTextRule{nameField(r, "to"), textField(r, "prompt"), nameField(r, "result"), timeout(r)});
        }},
        {"input-range", readRange},
        {"input-vote", [](const Json& r) {
            return rule(InputVoteRule{recipients(r), r.value("anonymous", false), textField(r, "prompt"),
                                      listField(r, "choices"), nameField(r, "result"), timeout(r)});
        }},
    };
    if (!r.is_object()) fail("a rule should be an object");
    const std::string kind = needText(r, "rule");
    const auto reader = readers.find(kind);
    if (reader == readers.end()) fail("there is no rule named \"" + kind + "\"");
    return reader->second(r);
}

ConfigVariant readSetting(const Json& json) {
    // A plain value is its own default
    const auto kindOfLiteral = json.is_boolean() ? "boolean" : json.is_number_integer() ? "integer" : "string";
    if (!json.is_object()) {
        if (!json.is_boolean() && !json.is_number_integer() && !json.is_string()) {
            fail("a setting should be a number, true, false, text, or an object with a \"kind\"");
        }
        ConfigVariant item = *makeConfigItem(kindOfLiteral, "");
        setConfigDefault(item, toValue(json));
        return item;
    }

    const std::string kind = needText(json, "kind");
    auto item = makeConfigItem(kind, needText(json, "prompt"));
    if (!item) fail("there is no kind of setting named \"" + kind + "\"");
    if (json.contains("range")) {
        auto* integer = std::get_if<IntegerConfig>(&*item);
        if (!integer) fail("only an integer setting can have a \"range\"");
        integer->rangeMin = static_cast<int>(toValue(need(json["range"], "min")));
        integer->rangeMax = static_cast<int>(toValue(need(json["range"], "max")));
        if (integer->rangeMin > integer->rangeMax) fail("\"range\" has a \"min\" above its \"max\"");
    }
    if (auto* choice = std::get_if<EnumConfig>(&*item)) {
        for (const auto& [name, description] : need(json, "choices").items()) {
            choice->choices[name] = description.get<std::string>();
            choice->choiceOrder.push_back(name);
        }
    }
    if (json.contains("default")) setConfigDefault(*item, toValue(json["default"]));
    return *item;
}

ValueTypeWrapper section(const Json& root, const std::string& key) {
    return inside("\"" + key + "\"", [&] {
        const Json& json = need(root, key);
        if (!json.is_object()) fail("it should be an object");
        return toValue(json);
    });
}

void needQuestions(const ValueTypeWrapper& pack, bool withChoices) {
    const char* shape = withChoices
        ? "It should be a list of questions like {\"question\": \"...\", \"choices\": [\"...\"], \"answer\": \"...\"}"
        : "It should be a list of questions like {\"question\": \"...\", \"answer\": \"...\"}";
    const ValueList* questions = pack.items();
    if (!questions || questions->empty()) fail(shape);
    for (const auto& question : *questions) {
        const ValueMap* fields = question.get().fields();
        if (!fields || !fields->contains("question") || !fields->contains("answer")) fail(shape);
        if (withChoices && (!fields->contains("choices") || !fields->at("choices").get().items() ||
                            fields->at("choices").get().items()->empty())) fail(shape);
    }
}

} // namespace

bool isNestedTooDeeply(std::string_view json) {
    constexpr int DEEPEST = 200;
    int depth = 0;
    bool isText = false;
    for (size_t i = 0; i < json.size(); ++i) {
        const char c = json[i];
        if (isText && c == '\\') ++i;
        else if (c == '"') isText = !isText;
        else if (isText) continue;
        else if (c == '[' || c == '{') { if (++depth > DEEPEST) return true; }
        else if (c == ']' || c == '}') --depth;
    }
    return false;
}

ValueTypeWrapper valueFromJson(const nlohmann::json& json) { return toValue(json); }

ValueTypeWrapper readUpload(const ConfigVariant& setting, const std::string& text) {
    if (isNestedTooDeeply(text)) fail("That has too many lists or objects inside each other");
    const Json json = Json::parse(text, nullptr, false);
    if (json.is_discarded()) fail("That isn't valid JSON");
    ValueTypeWrapper value = toValue(json);
    if (std::holds_alternative<QuestionAnswerConfig>(setting)) needQuestions(value, false);
    if (std::holds_alternative<MultipleChoiceConfig>(setting)) needQuestions(value, true);
    return value;
}

GameSpecification readJsonSpecification(const std::string& text) {
    if (isNestedTooDeeply(text)) fail("The file has too many lists or objects inside each other");
    const Json root = Json::parse(text); // its own error says which line is wrong
    if (!root.is_object()) fail("A game should be a JSON object");

    GameSpecification spec;
    inside("\"configuration\"", [&] {
        const Json& configuration = need(root, "configuration");
        spec.name = needText(configuration, "name");
        inside("\"player count\"", [&] {
            const Json& count = need(configuration, "player count");
            spec.player_range = {static_cast<int>(toValue(need(count, "min"))), static_cast<int>(toValue(need(count, "max")))};
            return 0;
        });
        const Json& audience = need(configuration, "audience");
        if (!audience.is_boolean()) fail("\"audience\" should be true or false");
        spec.audience = audience.get<bool>();
        for (const auto& [name, setting] : need(configuration, "setup").items()) {
            spec.setupConfigs.emplace(name, inside("\"" + name + "\"", [&] { return readSetting(setting); }));
            spec.setupConfigOrder.push_back(name);
        }
        return 0;
    });
    spec.constants = section(root, "constants");
    spec.variables = section(root, "variables");
    spec.perPlayer = section(root, "per-player");
    spec.perAudience = section(root, "per-audience");
    for (const auto& parsed : readRules(need(root, "rules"))) spec.rules.push_back(*parsed);
    return spec;
}
