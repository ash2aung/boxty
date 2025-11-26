#pragma once
#include "ExpressionEval.h"
#include "ControlStructures.h"
#include "RuleStructure.hpp"
// struct ExpressionEvaluator;

//Rule Structs
struct Extend;

struct RuleStructure;

using ListName = std::string;
using ControlVarName = std::string;
using ListExpression = std::string;
using Variable = std::string;
using StatementList = std::vector<RuleStructure>;
using IntegerExpression = std::string;

struct Extend{
    ListName list_name;
    ListExpression expr_name;
    Extend(ListName list_name, ListExpression expr_name);
};

struct Discard{
    ListName list_name;
    Expression expr;
    Discard(Expression new_expr, ListName new_name) : list_name(new_name), expr(new_expr){}
};


//Visitor pattern to be used here
struct RuleExecuter{
    ExpressionEvaluator* evaluator;
    MockGameState context;
    RuleExecuter(ValueTypeWrapper new_context) : context(new_context){}
    void operator()(std::monostate mono);
    void operator()(const ControlStructs::ForEach& rule);
    void operator()(const ControlStructs::Match& rule);
    void operator()(const ControlStructs::Loop& loop);
    void operator()(const ControlStructs::ParallelForEach& rule);
    // void operator()(const Extend& structure);
};

void execute_statement(RuleStructure& structure, RuleExecuter& exec);

