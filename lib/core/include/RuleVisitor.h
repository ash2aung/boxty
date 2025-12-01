#pragma once
#include "ExpressionEval.h"
#include <string>
#include <vector>
#include <variant>
#include <optional>
// #include "ControlStructures.h"
#include "ControlStructureRules.hpp"
#include "RuleStructure.hpp"
#include "GameSpecification.h" // Required to fit the current implementation of storing GameState
    // by reference instead of using a pointer Because GameState only forward declares GameSpec, 
    // it doesn't define it

//Rule Structs
struct Extend;
struct ControlStructures;

using ListName = std::string;
using ListExpression = std::string;
using Variable = std::string;
using RuleList = std::vector<RuleStructure>;
using IntegerExpression = std::string;


struct Extend{
    ListName list_name;
    ListExpression expr_name;
    Extend(ListName list_name, ListExpression expr_name);
};

// struct Discard{
//     ListName list_name;
//     Expression expr;
//     Discard(Expression new_expr, ListName new_name) : list_name(new_name), expr(new_expr){}
// };


//Visitor pattern to be used here
struct RuleExecuter{
    GameState& context;
    ExpressionEvaluator evaluator;

    RuleExecuter(GameState& new_context);

    // void setUpExpressionEvaluator();
    void operator()(std::monostate mono);
    // void operator()(const Extend& structure);
    void operator()(const ControlStructs::ForEach& rule);
    void operator()(const ControlStructs::Match& rule);
    void operator()(const ControlStructs::Loop& loop);
    void operator()(const ControlStructs::ParallelForEach& rule);
    void operator()(const MessageRule& structure);
    void operator()(const InputChoiceRule& structure);
    void operator()(const InputTextRule& structure);
    void operator()(const InputRangeRule& structure);
    void operator()(const InputVoteRule& structure);

};

void execute_rule(RuleStructure& structure, RuleExecuter& exec);

