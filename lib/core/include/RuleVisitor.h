#pragma once
#include "ExpressionEval.h"
#include <string>
#include <vector>
#include <variant>
#include <optional>
#include "ControlStructures.h"
#include "RuleStructure.hpp"

//Rule Structs
struct Extend;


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
    std::shared_ptr<ExpressionEvaluator> evaluator;
    std::shared_ptr<GameState> context;
    RuleExecuter(std::shared_ptr<GameState> new_context);
    void operator()(std::monostate mono);
    void operator()(const ControlStructs::ForEach& rule);
    void operator()(const ControlStructs::Match& rule);
    void operator()(const ControlStructs::Loop& loop);
    void operator()(const ControlStructs::ParallelForEach& rule);
    // void operator()(const Extend& structure);
    // operators for new rules
    void operator()(const MessageRule& structure);
    void operator()(const InputChoiceRule& structure);
    void operator()(const InputTextRule& structure);
    void operator()(const InputRangeRule& structure);
    void operator()(const InputVoteRule& structure);

};

void execute_statement(RuleStructure& structure, RuleExecuter& exec);

