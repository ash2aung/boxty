#pragma once
#include "ExpressionEval.h"
#include "ListOps.h"
#include <string>
#include <vector>
#include <variant>
#include <optional>
#include "ControlStructureRules.hpp"
#include "AssignmentRule.hpp"
#include "ListOpsRules.hpp"
#include "RuleStructure.hpp"
#include "GameSpecification.h" // Required to fit the current implementation of storing GameState
    // by reference instead of using a pointer Because GameState only forward declares GameSpec, 
    // it doesn't define it

//Rule Structs
struct ControlStructures;

enum RuleFlowSignal {
    INPUT_WAITING = 1
};

using List = ValueTypeWrapper::List;
using Map = ValueTypeWrapper::Map;
// added structs for message & input

using ListName = std::string;
using ControlVarName = std::string;
using Variable = std::string;
using ListExpression = std::string;
using RuleList = std::vector<RuleStructure>;
using IntegerExpression = std::string;


class GameEngine;
struct GameOutput;

//Visitor pattern to be used here
struct RuleExecuter{
    GameState& context;
    ExpressionEvaluator evaluator;

    RuleExecuter(GameState& new_context);


    ValueTypeWrapper& evaluateQualifiedIdentifier(QualifiedIdentifier identifier);

    GameEngine* engine = nullptr;
    GameOutput* output = nullptr;
    bool paused = false;
    inline void addEngine(GameEngine& e) { engine = &e; }
    inline void addGameOutput(GameOutput& o) { output = &o; }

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

    void operator()(const AssignmentRule& structure);

};

void execute_rule(RuleStructure& structure, RuleExecuter& exec);

void replaceAll(std::string& s,
                const std::string& from,
                const std::string& to);

std::string formatMessageTemplate(RuleExecuter& exec,
                                  std::string raw);