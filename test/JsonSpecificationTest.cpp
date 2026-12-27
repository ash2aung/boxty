#include "TestGame.h"
#include "Protocol.h"

namespace {

std::string game(const std::string& rules, const std::string& setup = "{}", const std::string& extra = "") {
    return R"({"configuration": {"name": "G", "player count": {"min": 1, "max": 2}, "audience": false, "setup": )" + setup +
           R"(}, "constants": {}, "variables": {"list": [], "n": 0)" + extra + R"(}, "per-player": {}, "per-audience": {}, "rules": )" + rules + "}";
}

std::string problemWith(const std::string& text) {
    try {
        checkSpecification(readJsonSpecification(text));
    } catch (const std::exception& e) {
        return e.what();
    }
    return "";
}

void expectProblem(const std::string& text, const std::string& part) {
    EXPECT_NE(problemWith(text).find(part), std::string::npos) << "Expected '" << part << "' in: " << problemWith(text);
}

} // namespace

TEST(JsonSpecification, SetupKinds) {
    const auto spec = readJsonSpecification(game("[]", R"({
        "Rounds": 10, "Fast": true, "Title": "Hi",
        "Lives": {"kind": "integer", "prompt": "Lives?", "range": {"min": 1, "max": 9}, "default": 3},
        "Mode": {"kind": "enum", "prompt": "Mode?", "choices": {"easy": "Slow", "hard": "Quick"}},
        "Quiz": {"kind": "question-answer", "prompt": "Upload"},
        "Pack": {"kind": "multiple-choice", "prompt": "Upload"}})"));
    EXPECT_EQ(spec.name, "G");
    EXPECT_EQ(spec.player_range, std::make_pair(1, 2));
    EXPECT_EQ(spec.setupConfigOrder, (std::vector<std::string>{"Rounds", "Fast", "Title", "Lives", "Mode", "Quiz", "Pack"}));
    EXPECT_EQ(std::get<IntegerConfig>(spec.setupConfigs.at("Rounds")).defaultValue, 10);
    EXPECT_EQ(std::get<BooleanConfig>(spec.setupConfigs.at("Fast")).defaultValue, true);
    EXPECT_EQ(std::get<StringConfig>(spec.setupConfigs.at("Title")).defaultValue, "Hi");
    EXPECT_EQ(std::get<IntegerConfig>(spec.setupConfigs.at("Lives")).rangeMax, 9);
    EXPECT_FALSE(std::get<EnumConfig>(spec.setupConfigs.at("Mode")).defaultValue);
    EXPECT_TRUE(std::holds_alternative<QuestionAnswerConfig>(spec.setupConfigs.at("Quiz")));
    EXPECT_TRUE(std::holds_alternative<MultipleChoiceConfig>(spec.setupConfigs.at("Pack")));
}

TEST(JsonSpecification, MistakesSayWhereTheyAre) {
    expectProblem("{", "parse error at line 1");
    expectProblem("[]", "should be a JSON object");
    expectProblem("{}", "\"configuration\" is missing");
    expectProblem(game(R"([{"rule": "dance"}])"), "no rule named \"dance\"");
    expectProblem(game(R"([{"rule": "reverse", "list": "list"}, {"rule": "add", "to": "n"}])"), "rule 2 (add): \"value\"");
    expectProblem(game(R"([{"rule": "loop", "rules": []}])"), "\"while\" or \"until\"");
    expectProblem(game(R"([{"rule": "timer", "duration": 1, "mode": "soon", "rules": []}])"), "\"mode\"");
    expectProblem(game(R"([{"rule": "global-message", "value": "{n"}])"), "Unmatched");
    expectProblem(game("[]", R"({"X": {"kind": "colour", "prompt": "?"}})"), "colour");
    expectProblem(game("[]", R"({"X": null})"), "\"X\"");
    expectProblem(game("[]", "{}", R"(, "x": null)"), "null");
    expectProblem(game("[]", "{}", R"(, "x": 99999999999)"), "too large");
}

TEST(JsonSpecification, UnknownNamesAreFoundBeforeTheGameStarts) {
    EXPECT_EQ(problemWith(game(R"([{"rule": "foreach", "list": "players", "element": "p", "rules": [
        {"rule": "assign", "to": "p.x", "value": "n"}]}])")), "");
    expectProblem(game(R"([{"rule": "global-message", "value": "{lizt}"}])"), "nothing is named 'lizt'");
    expectProblem(game(R"([{"rule": "extend", "target": "nobody", "list": [1]}])"), "'nobody'");
    // p only exists inside the loop
    expectProblem(game(R"([{"rule": "foreach", "list": "players", "element": "p", "rules": []},
                           {"rule": "message", "to": "p", "value": "x"}])"), "'p'");
    expectProblem(game(R"([{"rule": "add", "to": "configuration.Rounds", "value": 1}])", R"({"Rounds": 1})"), "can't change");
    expectProblem(game(R"([{"rule": "global-message", "value": "{list.explode(1)}"}])"), "explode");
    expectProblem(game("[]", "{}", R"(, "players": [])"), "more than once");
}

TEST(Settings, TextBecomesAValue) {
    const auto spec = readJsonSpecification(game("[]", R"({
        "Rounds": {"kind": "integer", "prompt": "Rounds", "range": {"min": 1, "max": 9}, "default": 3},
        "Fast": true, "Title": {"kind": "string", "prompt": "Title"},
        "Mode": {"kind": "enum", "prompt": "Mode", "choices": {"easy": "Slow", "hard": "Quick"}},
        "Pack": {"kind": "multiple-choice", "prompt": "Pack"}, "Quiz": {"kind": "question-answer", "prompt": "Quiz"}})"));
    auto value = [&](const std::string& name, const std::string& text) {
        return ValueTypeWrapper::toDisplay(settingFromText(spec.setupConfigs.at(name), text));
    };
    EXPECT_EQ(value("Rounds", ""), "3");
    EXPECT_EQ(value("Rounds", " 7 "), "7");
    for (const char* wrong : {"0", "10", "x", "3x", "99999999999"}) EXPECT_THROW(value("Rounds", wrong), std::runtime_error) << wrong;
    EXPECT_EQ(value("Fast", "No"), "false");
    EXPECT_THROW(value("Fast", "maybe"), std::runtime_error);
    EXPECT_EQ(value("Title", "My Game"), "My Game");
    EXPECT_THROW(value("Title", ""), std::runtime_error);
    EXPECT_EQ(value("Mode", "HARD"), "hard");
    EXPECT_THROW(value("Mode", "medium"), std::runtime_error);

    EXPECT_NO_THROW(value("Pack", R"([{"question": "1+1?", "choices": ["1", "2"], "answer": "2"}])"));
    EXPECT_THROW(value("Pack", R"([{"question": "1+1?", "answer": "2"}])"), std::runtime_error);
    EXPECT_THROW(value("Pack", "[]"), std::runtime_error);
    EXPECT_THROW(value("Pack", "not json"), std::runtime_error);
    EXPECT_NO_THROW(value("Quiz", R"([{"question": "1+1?", "answer": "2"}])"));
    EXPECT_THROW(value("Quiz", R"({"question": "1+1?"})"), std::runtime_error);
}
