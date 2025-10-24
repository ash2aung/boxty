#include <gtest/gtest.h>
#include "GameEngine.h"

// ✅ Helper, build sample rules
static Rule makeRule(Rule::Type type) {
    Rule r;
    r.type = type;
    r.playerId = "player1";
    r.prompt = "Test prompt";
    r.target = "targetVar";
    r.timeout = 5;
    r.choices = {"a", "b", "c"};
    r.min = 1;
    r.max = 10;
    return r;
}


// Test createInputFromRule()
TEST(GameEngineTest, CreatesCorrectInputObjects) {
    GameEngine engine({});

    Rule choiceRule = makeRule(Rule::Type::InputChoice);
    auto choiceInput = engine.createInputFromRule(choiceRule);
    EXPECT_NE(choiceInput, nullptr);
    EXPECT_NE(choiceInput->requestInput().find("input choice"), std::string::npos);

    Rule textRule = makeRule(Rule::Type::InputText);
    auto textInput = engine.createInputFromRule(textRule);
    EXPECT_NE(textInput, nullptr);
    EXPECT_NE(textInput->requestInput().find("input text"), std::string::npos);

    Rule rangeRule = makeRule(Rule::Type::InputRange);
    auto rangeInput = engine.createInputFromRule(rangeRule);
    EXPECT_NE(rangeInput, nullptr);
    EXPECT_NE(rangeInput->requestInput().find("input range"), std::string::npos);

    Rule voteRule = makeRule(Rule::Type::InputVote);
    auto voteInput = engine.createInputFromRule(voteRule);
    EXPECT_NE(voteInput, nullptr);
    EXPECT_NE(voteInput->requestInput().find("input vote"), std::string::npos);
}


// Test processRules()
TEST(GameEngineTest, ProcessRulesBuildsAllInputs) {
    std::vector<Rule> rules = {
        makeRule(Rule::Type::InputChoice),
        makeRule(Rule::Type::InputText),
        makeRule(Rule::Type::InputRange),
        makeRule(Rule::Type::InputVote)
    };

    // Redirect cout to capture the printed text
    testing::internal::CaptureStdout();
    GameEngine engine(rules);
    engine.processRules();
    std::string output = testing::internal::GetCapturedStdout();

    // Verify all input types appear in console output
    EXPECT_NE(output.find("input choice"), std::string::npos);
    EXPECT_NE(output.find("input text"), std::string::npos);
    EXPECT_NE(output.find("input range"), std::string::npos);
    EXPECT_NE(output.find("input vote"), std::string::npos);

    // Verify simulated player responses appear
    EXPECT_NE(output.find("Player responded: example-response"), std::string::npos);
}