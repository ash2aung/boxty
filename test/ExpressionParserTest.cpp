#include <gtest/gtest.h>
#include "ExpressionEval.h"
#include "ExpressionParser.h"
#include "GameSpecification.h"

class ExpressionParserTest : public ::testing::Test {
protected:
    ExpressionParserTest() : state(std::make_shared<const GameSpecification>()) {
        state.addPlayer(User("Ann"));
        state.addPlayer(User("Bob"));
        set("Ann", "wins", 1);
        set("Bob", "wins", 4);
        ValueList numbers;
        for (int n : {3, 1, 2}) numbers.emplace_back(ValueTypeWrapper(n));
        state.setValue("numbers", ValueTypeWrapper(ValueType(numbers)));
        state.setValue("five", ValueTypeWrapper(5));
    }

    void set(const std::string& player, const std::string& field, int value) {
        (*state.getPerPlayer()[player].fields())[field] = ValueTypeWrapper(value);
    }

    std::string eval(const std::string& text) {
        const Expression e = parseExpression(text);
        ExpressionEvaluator evaluator(state);
        return ValueTypeWrapper::toDisplay(evaluateExpression(e, evaluator));
    }

    std::string fill(const std::string& text) {
        const Expression e{ExpressionType(parseTemplate(text))};
        ExpressionEvaluator evaluator(state);
        return ValueTypeWrapper::toDisplay(evaluateExpression(e, evaluator));
    }

    GameState state;
};

TEST_F(ExpressionParserTest, Arithmetic) {
    EXPECT_EQ(eval("1 + 2 * 3"), "7");
    EXPECT_EQ(eval("(1 + 2) * 3"), "9");
    EXPECT_EQ(eval("10 - 3 - 2"), "5");
    EXPECT_EQ(eval("7 / 2"), "3");
    EXPECT_EQ(eval("7 % 4"), "3");
    EXPECT_EQ(eval("-five + 6"), "1");
    EXPECT_EQ(eval("five-1"), "4");
    EXPECT_THROW(eval("1 / 0"), std::runtime_error);
    EXPECT_THROW(eval("2147483647 + 1"), std::runtime_error);
    EXPECT_THROW(eval("99999999999"), std::runtime_error);
    EXPECT_THROW(eval("1 + 'a'"), std::runtime_error);
}

TEST_F(ExpressionParserTest, Conditions) {
    EXPECT_EQ(eval("1 < 2 && 2 <= 2 && 3 > 2 && 3 >= 3"), "true");
    EXPECT_EQ(eval("five = 5"), "true");
    EXPECT_EQ(eval("five == 5"), "true");
    EXPECT_EQ(eval("five != 5"), "false");
    EXPECT_EQ(eval("'a' != 5"), "true");
    EXPECT_EQ(eval("!(true && false) || false"), "true");
    EXPECT_EQ(eval("true || missing"), "true"); // the right side isn't needed
    EXPECT_THROW(eval("'a' < 5"), std::runtime_error);
    EXPECT_THROW(eval("five && true"), std::runtime_error);
}

TEST_F(ExpressionParserTest, Lists) {
    EXPECT_EQ(eval("numbers.size"), "3");
    EXPECT_EQ(eval("numbers.size()"), "3");
    EXPECT_EQ(eval("numbers.contains(2)"), "true");
    EXPECT_EQ(eval("numbers.contains(9)"), "false");
    EXPECT_EQ(eval("numbers.collect(n, n > 1)"), "3, 2");
    EXPECT_EQ(eval("numbers.collect(n, n > 1).size"), "2");
    EXPECT_EQ(eval("3.upfrom(1)"), "1, 2, 3");
    EXPECT_EQ(eval("0.upfrom(1).size"), "0");
    EXPECT_EQ(eval("[1, 'x', [2]].size"), "3");
    EXPECT_THROW(eval("2000000000.upfrom(1)"), std::runtime_error);
}

TEST_F(ExpressionParserTest, People) {
    EXPECT_EQ(eval("players.elements.name"), "Ann, Bob");
    EXPECT_EQ(eval("players.name"), "Ann, Bob");
    EXPECT_EQ(eval("players.elements.wins"), "1, 4");
    EXPECT_EQ(eval("players.collect(p, p.wins > 1).name"), "Bob");
    EXPECT_EQ(eval("players.elements.unset.size"), "0"); // nobody has it yet
}

TEST_F(ExpressionParserTest, Templates) {
    EXPECT_EQ(fill("{five} of {numbers.size}: {players.name}"), "5 of 3: Ann, Bob");
    EXPECT_EQ(fill("{{five}} is {five}"), "{five} is 5");
    EXPECT_EQ(fill(""), "");
    EXPECT_THROW(parseTemplate("{five"), std::runtime_error);
    EXPECT_THROW(parseTemplate("five}"), std::runtime_error);
}

TEST_F(ExpressionParserTest, Mistakes) {
    for (const char* text : {"", "1 +", "(1", "a..b", "a b", "'open", "[1, 2", "f(", "@"}) {
        EXPECT_THROW(parseExpression(text), std::runtime_error) << text;
    }
    EXPECT_THROW(parseExpression(std::string(5000, '(')), std::runtime_error);
    EXPECT_THROW(parseExpression(std::string(5000, '!')), std::runtime_error);
    EXPECT_THROW(eval("missing"), std::runtime_error);
    EXPECT_THROW(eval("five.name"), std::runtime_error);
    EXPECT_THROW(eval("numbers.explode(1)"), std::runtime_error);
    EXPECT_EQ(parseQualifiedName("a.b.c"), (std::vector<std::string>{"a", "b", "c"}));
    EXPECT_THROW(parseQualifiedName("a + b"), std::runtime_error);
}
