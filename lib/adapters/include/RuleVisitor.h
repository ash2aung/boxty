#pragma once
#include <string>
#include "GameSpecification.h"
#include <variant>
#include <utility>


struct MockGameState{
    MockGameState(ValueTypeWrapper c) : constants(c){}
    ValueTypeWrapper constants;
    ValueTypeWrapper variables;
    ValueTypeWrapper state;
};

struct ForEach;
struct Match;
struct Extend;

using RuleStructure = std::variant<
    std::monostate,
    ForEach,
    Match,
    Extend
>;

using ListName = std::string;
using ControlVarName = std::string;
using ListExpression = std::string;
using MatchExpression = std::string;
using MatchCandidate = std::string;

using StatementList = std::vector<RuleStructure>;
using MatchPair = std::pair<MatchCandidate, StatementList>;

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




struct RuleExecuter{
    MockGameState context;
    RuleExecuter(ValueTypeWrapper new_context) : context(new_context){}
    void operator()(const ForEach& structure);
    void operator()(const Match& structure);
    void operator()(const Extend& structure);
};

