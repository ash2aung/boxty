#pragma once
#include <string>
#include "ValueType.h"
#include <variant>
#include <utility>
#include <memory>

enum ExprType {
  CALLING_EXPR,
  IDENTIFIER_EXPR,
  COMPOUND_EXPR,
  NONE
};


struct ExpressionEvaluator;
struct Expression; 
using BuiltIn = std::string;
using Number = int;

struct ArgumentListExpression{
    std::vector<std::shared_ptr<Expression>> base_expr;
    bool empty;
};

struct CallingExpression{
    std::shared_ptr<Expression> base_expr;
    BuiltIn method_name;
    ArgumentListExpression list;
};


using IdentifierExpression = std::string;

struct CompoundExpression{
    std::vector<IdentifierExpression> exprs;
};


using ExpressionType = std::variant<
    std::monostate,
    Number,
    CallingExpression,
    IdentifierExpression,
    CompoundExpression,
    ArgumentListExpression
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
};

struct ExpressionEvaluator{
    // ExpressionEvaluator
    std::shared_ptr<MockGameState> context;
    ExpressionEvaluator(MockGameState& gs);
    ValueTypeWrapper operator()(const CallingExpression& structure);
    ValueTypeWrapper operator()(const IdentifierExpression& structure);
    ValueTypeWrapper operator()(const CompoundExpression& structure);
    ValueTypeWrapper operator()(const ArgumentListExpression& structure);
    ValueTypeWrapper operator()(const Number& structure);
    ValueTypeWrapper operator()(std::monostate mono);
};

ValueTypeWrapper evaluateExpression(Expression expression, ExpressionEvaluator& exec);
