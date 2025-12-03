#include <gtest/gtest.h>
#include "RuleVisitor.h"
#include "RulesScore.h"
#include "ValueType.h"

static ValueTypeWrapper makeFakeContext() {
    ValueTypeWrapper ctx;
    ctx.value = std::unordered_map<std::string, boost::recursive_wrapper<ValueTypeWrapper>>{};
    return ctx;
}

TEST(RuleExecuterTest, VisitsScoresRule) {
    // 1. Create Scores rule
    Scores rule;
    rule.keys = {"wins", "choice"};
    // 2. Put inside RuleStructure variant
    RuleStructure s = rule;
    // 3. Fake context
    ValueTypeWrapper ctx = makeFakeContext();
    // 4. Create RuleExecuter
    RuleExecuter exec(ctx);
    // 5. Capture stdout for test
    testing::internal::CaptureStdout();
    execute_statement(s, exec);
    std::string output = testing::internal::GetCapturedStdout();
    // 6. Test that Scores visitor was called
    EXPECT_NE(output.find("Scores rule triggered"), std::string::npos);
    EXPECT_NE(output.find("wins"), std::string::npos);
    EXPECT_NE(output.find("choice"), std::string::npos);
}
