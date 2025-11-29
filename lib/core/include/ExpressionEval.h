#pragma once
#include <string>
#include "ValueType.h"
#include "GameState.h"
#include <variant>
#include <utility>
#include <memory>

enum ExprType {
  CALLING_EXPR,
  IDENTIFIER_EXPR,
  COMPOUND_EXPR,
  STRING_LITERAL_EXPR,
  EQUALITY,
  OR,
  ADD,
  NEGATED,
  NUMBER,
  BOOL,
  NONE
};


struct ExpressionEvaluator;
struct Expression; 
using BuiltIn = std::string;
using Number = int;

struct ArgumentList{
    std::vector<std::shared_ptr<Expression>> base_expr;
    bool empty;
};

struct CallingExpression{
    std::shared_ptr<Expression> base_expr;
    BuiltIn method_name;
    ArgumentList list;
};

struct MathExpression{
    std::shared_ptr<Expression> lefthand;
    std::shared_ptr<Expression> righthand;
    std::string _operator;
};

struct NegatedExpression{
    std::shared_ptr<Expression> base;
};

using IdentifierExpression = std::string;

struct CompoundExpression{
    std::vector<IdentifierExpression> exprs;
};

struct StringLiteralExpression {
    std::string rawText;
    // Each interpolation: (start_position, identifier_or_compound_expr)
    std::vector<std::pair<size_t, std::string>> interpolations;
    
    StringLiteralExpression() = default;
    StringLiteralExpression(const std::string& text) : rawText(text) {}
};
//examples: ||, =, &&
struct BooleanExpression{
    std::shared_ptr<Expression> lefthand;
    std::shared_ptr<Expression> righthand;
    std::string _operator;
};

using Boolean = bool;

using ExpressionType = std::variant<
    std::monostate,
    Number,
    Boolean, //Expression where you just have a boolean underneath
    CallingExpression,
    IdentifierExpression,
    CompoundExpression,
    ArgumentListExpression,
    StringLiteralExpression,
    BooleanExpression, //Expression that results in boolean like: expr1 || expr2
    NegatedExpression,
    MathExpression //consists of expression like: expression + expression, etc.
>; //to be visited by ExpressionEvaluator


struct Expression{
    ExpressionType type;
    Expression() = default;
    Expression(ExpressionType t) : type(t){}
};

struct MockGameState{
    MockGameState(const ValueTypeWrapper& c);
    MockGameState(const ValueTypeWrapper& c, const ValueTypeWrapper& v) : constants(c), variables(v) {}

    ValueTypeWrapper constants;
    ValueTypeWrapper variables; 
    ValueTypeWrapper state;
    ValueTypeWrapper& operator[](std::string key);
    void setValue(std::string key, ValueTypeWrapper& v);
};


struct ExpressionEvaluator{
    
    std::shared_ptr<GameState> context;
    std::optional<ValueTypeWrapper> handleContains(ValueTypeWrapper& callee, ArgumentList args);
    std::optional<ValueTypeWrapper> handleCollect(ValueTypeWrapper& callee, ArgumentList args);
    std::optional<ValueTypeWrapper> handleBuiltIn(BuiltIn method_name, ValueTypeWrapper& callee, ArgumentList args);
    std::optional<ValueTypeWrapper> handleUpFrom(ValueTypeWrapper& callee, ArgumentList args);
    std::optional<ValueTypeWrapper> handleSize(ValueTypeWrapper& callee, ArgumentList args);
    
    ExpressionEvaluator(GameState& gs);
    ValueTypeWrapper operator()(const CallingExpression& structure);
    ValueTypeWrapper operator()(const IdentifierExpression& structure);
    ValueTypeWrapper operator()(const CompoundExpression& structure);
    ValueTypeWrapper operator()(const ArgumentListExpression& structure);
    ValueTypeWrapper operator()(const BooleanExpression& structure);
    ValueTypeWrapper operator()(const NegatedExpression& structure);
    ValueTypeWrapper operator()(const MathExpression& structure);
    ValueTypeWrapper operator()(const StringLiteralExpression& structure);
    ValueTypeWrapper operator()(const Number& structure);
    ValueTypeWrapper operator()(const Boolean& structure);
    ValueTypeWrapper operator()(std::monostate mono);
};

ValueTypeWrapper evaluateExpression(Expression expression, ExpressionEvaluator& exec);
std::vector<ValueTypeWrapper> handleArgumentList(const ArgumentList& structure,  ExpressionEvaluator& eval);
std::string interpolateString(const std::string& rawText, 
                              const std::vector<std::pair<size_t, std::string>>& interpolations,
                              ExpressionEvaluator& eval);
