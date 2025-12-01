#pragma once
#include "ExpressionEval.h"
#include "ListOps.h"
#include <string>
#include <vector>
#include <variant>
#include <optional>
#include "ControlStructureRules.hpp"
#include "RuleStructure.hpp"
#include "GameSpecification.h" // Required to fit the current implementation of storing GameState
    // by reference instead of using a pointer Because GameState only forward declares GameSpec, 
    // it doesn't define it

//Rule Structs
struct ControlStructures;
 struct Extend;
struct Discard;

using List = ValueTypeWrapper::List;
using Map = ValueTypeWrapper::Map;
// added structs for message & input

using ListName = std::string;
using ControlVarName = std::string;
using Variable = std::string;
using ListExpression = std::string;
using RuleList = std::vector<RuleStructure>;
using IntegerExpression = std::string;


struct Extend{
    ListName list_name;
    Expression expression;
    Extend(ListName listname, Expression expression) : list_name(listname), expression(expression){}
};

struct Discard{
    ListName list_name;
    Expression expression;
    Discard(ListName listname, Expression expression) : list_name(listname), expression(expression){}
};

//Visitor pattern to be used here
struct RuleExecuter{
    GameState& context;
    ExpressionEvaluator evaluator;

    RuleExecuter(GameState& new_context);

    // void setUpExpressionEvaluator();
    void operator()(std::monostate mono);
  
    void operator()(const Extend& structure);
    void operator()(const Discard& structure);
  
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

