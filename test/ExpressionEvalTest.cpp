#include <gtest/gtest.h>
#include "TreeInterpreter.h"
#include "GameState.h"
#include <iostream>
#include <string>
#include <functional>

class ExpressionEvalTest : public ::testing::Test
{
protected:
    void SetUp() override
    {
        interpreter = new TreeInterpreter();
        gameFile = "RockPaperScissors.game";
    }

    void TearDown() override
    {
        delete interpreter;
        interpreter = nullptr;
    }

    TreeInterpreter* interpreter;
    std::string gameFile;
};

// String Literal Expressions
TEST_F(ExpressionEvalTest, BasicStringWithoutInterpolation)
{
    std::string text = "Hello World";
    GameSpecification spec = interpreter->createSpecification(gameFile);
    auto gs = std::make_shared<GameState>(std::make_shared<const GameSpecification>(spec));
    
    ExpressionEvaluator eval(*gs);
    
    // Create a simple string expression
    StringLiteralExpression strExpr;
    strExpr.rawText = text;
    
    Expression expr;
    expr.type = strExpr;
    
    ValueTypeWrapper result = evaluateExpression(expr, eval);
    
    ASSERT_TRUE(boost::variant2::holds_alternative<std::string>(result.value));
    std::string resultStr = boost::variant2::get<std::string>(result.value);
    EXPECT_EQ(resultStr, text);
}

TEST_F(ExpressionEvalTest, SingleVariableInterpolation)
{
    GameSpecification spec = interpreter->createSpecification(gameFile);
    auto gs = std::make_shared<GameState>(std::make_shared<const GameSpecification>(spec));
    
    // Set up a variable
    ValueTypeWrapper& variables = gs->getVariables();
    Map& varMap = boost::variant2::get<Map>(variables.value);
    ValueTypeWrapper roundValue(5);
    varMap["round"] = boost::recursive_wrapper<ValueTypeWrapper>(roundValue);
    
    ExpressionEvaluator eval(*gs);
    
    // Create string with interpolation: "Round {round}"
    StringLiteralExpression strExpr;
    strExpr.rawText = "Round {round}";
    strExpr.interpolations.push_back({6, "round"});
    
    Expression expr;
    expr.type = strExpr;
    
    ValueTypeWrapper result = evaluateExpression(expr, eval);
    
    ASSERT_TRUE(boost::variant2::holds_alternative<std::string>(result.value));
    std::string resultStr = boost::variant2::get<std::string>(result.value);
    EXPECT_EQ(resultStr, "Round 5");
}

TEST_F(ExpressionEvalTest, MultipleVariableInterpolation)
{
    GameSpecification spec = interpreter->createSpecification(gameFile);
    auto gs = std::make_shared<GameState>(std::make_shared<const GameSpecification>(spec));
    
    // Set up variables
    ValueTypeWrapper& variables = gs->getVariables();
    Map& varMap = boost::variant2::get<Map>(variables.value);
    
    ValueTypeWrapper roundValue(3);
    ValueTypeWrapper maxRoundsValue(10);
    varMap["round"] = boost::recursive_wrapper<ValueTypeWrapper>(roundValue);
    varMap["maxRounds"] = boost::recursive_wrapper<ValueTypeWrapper>(maxRoundsValue);
    
    ExpressionEvaluator eval(*gs);
    
    // Create string: "Round {round} of {maxRounds}"
    StringLiteralExpression strExpr;
    strExpr.rawText = "Round {round} of {maxRounds}";
    strExpr.interpolations.push_back({6, "round"});
    strExpr.interpolations.push_back({17, "maxRounds"});
    
    Expression expr;
    expr.type = strExpr;
    
    ValueTypeWrapper result = evaluateExpression(expr, eval);
    
    ASSERT_TRUE(boost::variant2::holds_alternative<std::string>(result.value));
    std::string resultStr = boost::variant2::get<std::string>(result.value);
    EXPECT_EQ(resultStr, "Round 3 of 10");
}

TEST_F(ExpressionEvalTest, CompoundExpressionInterpolation)
{
    GameSpecification spec = interpreter->createSpecification(gameFile);
    auto gs = std::make_shared<GameState>(std::make_shared<const GameSpecification>(spec));
    
    // Set up a player map with a name
    ValueTypeWrapper& variables = gs->getVariables();
    Map& varMap = boost::variant2::get<Map>(variables.value);
    
    Map playerMap;
    ValueTypeWrapper nameValue("Alice");
    playerMap["name"] = boost::recursive_wrapper<ValueTypeWrapper>(nameValue);
    ValueTypeWrapper playerWrapper(playerMap);
    varMap["player"] = boost::recursive_wrapper<ValueTypeWrapper>(playerWrapper);
    
    ExpressionEvaluator eval(*gs);
    
    // Create string: "{player.name}, choose your weapon!"
    StringLiteralExpression strExpr;
    strExpr.rawText = "{player.name}, choose your weapon!";
    strExpr.interpolations.push_back({0, "player.name"});
    
    Expression expr;
    expr.type = strExpr;
    
    ValueTypeWrapper result = evaluateExpression(expr, eval);
    
    ASSERT_TRUE(boost::variant2::holds_alternative<std::string>(result.value));
    std::string resultStr = boost::variant2::get<std::string>(result.value);
    EXPECT_EQ(resultStr, "Alice, choose your weapon!");
}

TEST_F(ExpressionEvalTest, InterpolationWithDifferentTypes)
{
    GameSpecification spec = interpreter->createSpecification(gameFile);
    auto gs = std::make_shared<GameState>(std::make_shared<const GameSpecification>(spec));
    
    // Set up variables of different types
    ValueTypeWrapper& variables = gs->getVariables();
    Map& varMap = boost::variant2::get<Map>(variables.value);
    
    ValueTypeWrapper intValue(42);
    ValueTypeWrapper boolValue(true);
    ValueTypeWrapper strValue("test");
    
    varMap["number"] = boost::recursive_wrapper<ValueTypeWrapper>(intValue);
    varMap["flag"] = boost::recursive_wrapper<ValueTypeWrapper>(boolValue);
    varMap["text"] = boost::recursive_wrapper<ValueTypeWrapper>(strValue);
    
    ExpressionEvaluator eval(*gs);
    
    // Create string: "Number: {number}, Flag: {flag}, Text: {text}"
    StringLiteralExpression strExpr;
    strExpr.rawText = "Number: {number}, Flag: {flag}, Text: {text}";
    strExpr.interpolations.push_back({8, "number"});
    strExpr.interpolations.push_back({23, "flag"});
    strExpr.interpolations.push_back({36, "text"});
    
    Expression expr;
    expr.type = strExpr;
    
    ValueTypeWrapper result = evaluateExpression(expr, eval);
    
    ASSERT_TRUE(boost::variant2::holds_alternative<std::string>(result.value));
    std::string resultStr = boost::variant2::get<std::string>(result.value);
    EXPECT_EQ(resultStr, "Number: 42, Flag: true, Text: test");
}


// NOTE: Currently no failure occurs if a nonexistant variable is accessed.
// TEST_F(ExpressionEvalTest, InterpolationThrowsOnMissingVariable)
// {
//     GameSpecification spec = interpreter->createSpecification(gameFile);
//     auto gs = std::make_shared<GameState>(std::make_shared<const GameSpecification>(spec));
    
//     ExpressionEvaluator eval(*gs);
    
//     // Create string with non-existent variable
//     StringLiteralExpression strExpr;
//     strExpr.rawText = "Value: {nonExistent}";
//     strExpr.interpolations.push_back({7, "nonExistent"});
    
//     Expression expr;
//     expr.type = strExpr;
    
//     // Should throw when trying to evaluate non-existent variable
//     EXPECT_THROW(evaluateExpression(expr, eval), std::runtime_error);
// }
