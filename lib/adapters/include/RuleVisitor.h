#pragma once
#include <string>
#include "GameSpecification.h"
#include <variant>
#include <utility>


struct ExpressionEvaluator;

//Rule Structs
struct ForEach;
struct Match;
struct Extend;

//expression structs
struct BuiltIn;
struct DiscardExpression;

using RuleStructure = std::variant<
    std::monostate,
    ForEach,
    Match,
    Extend
>; //to be visited by RuleExecuter

using Expression = std::variant<
    std::monostate,
    DiscardExpression,
    BuiltIn
>; //to be visited by ExpressionEvaluator

using Integer = int;
using ListName = std::string;
using ControlVarName = std::string;
using ListExpression = std::string;
using MatchExpression = std::string;
using MatchCandidate = std::string;
using Variable = std::string; //
using StatementList = std::vector<RuleStructure>;
using MatchPair = std::pair<MatchCandidate, StatementList>;
using IntegerExpression = std::string;


/*expression nodes to be visited*/
struct DiscardExpression{
    IntegerExpression expr;
    DiscardExpression(IntegerExpression new_expr) : expr(new_expr){}
};

struct BuiltIn{
    std::unique_ptr<Expression> base;
    std::string method;
};



/*rule nodes to be visited*/
struct ForEach {
    ListName list_name;
    ControlVarName var_name;
    StatementList statementList;
    ForEach(ListName listname, ControlVarName varname) : list_name(listname), var_name(varname){}
};

struct Match{
    MatchExpression expression;
    std::vector<MatchPair> candidates;
};

struct Extend{
    ListName list_name;
    ListExpression expr_name;
    Extend(ListName list_name, ListExpression expr_name);
};

struct Discard{
    ListName list_name;
    DiscardExpression expr;
};



struct MockGameState{
    MockGameState(ValueTypeWrapper c) : constants(c){}
    ValueTypeWrapper constants;
    ValueTypeWrapper variables;
    ValueTypeWrapper state;
};
//Visitor pattern to be used here
struct RuleExecuter{
    // ExpressionEvaluator evaluator;
    MockGameState context;
    RuleExecuter(ValueTypeWrapper new_context) : context(new_context){}
    void operator()(const ForEach& structure);
    void operator()(const Match& structure);
    void operator()(const Extend& structure);
    void operator()(std::monostate mono);
};




// struct ExpressionEvaluator{
//     MockGameState& context;
// };

void execute_statement(RuleStructure& structure, RuleExecuter& exec);
