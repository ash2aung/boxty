#pragma once
#include "ExpressionEval.h"
#include "ListOps.h"
// struct ExpressionEvaluator;

//Rule Structs
struct ForEach;
struct Match;
struct Extend;
struct Discard;

using List = ValueTypeWrapper::List;
using Map = ValueTypeWrapper::Map;

using RuleStructure = std::variant<
    std::monostate,
    ForEach,
    Match,
    Extend,
    Discard
>; //to be visited by RuleExecuter


using ListName = std::string;
using ControlVarName = std::string;
using ListExpression = Expression;
using MatchExpression = std::string;
using MatchCandidate = std::string;
using Variable = std::string; //
using StatementList = std::vector<RuleStructure>;
using MatchPair = std::pair<MatchCandidate, StatementList>;
using IntegerExpression = std::string;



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
    ListExpression expression;
    Extend(ListName listname, ListExpression expression) : list_name(listname), expression(expression){}
};

struct Discard{
    ListName list_name;
    ListExpression expression;
    Discard(ListName listname, ListExpression expression) : list_name(listname), expression(expression){}
};


//Visitor pattern to be used here
struct RuleExecuter{
    ExpressionEvaluator* evaluator;
    MockGameState context;
    RuleExecuter(ValueTypeWrapper new_context) : context(new_context){}
    void operator()(std::monostate mono);
    void operator()(const ForEach& structure);
    void operator()(const Match& structure);
    void operator()(const Extend& structure);
    void operator()(const Discard& structure);
};

void execute_statement(RuleStructure& structure, RuleExecuter& exec);

