#pragma once
#include "ExpressionEval.h"
#include "ListOps.h"
#include <string>
#include <vector>
#include <variant>
#include <optional>

// struct ExpressionEvaluator;

//Rule Structs
struct ForEach;
// struct Match;
 struct Extend;
struct Discard;

using List = ValueTypeWrapper::List;
using Map = ValueTypeWrapper::Map;
// added structs for message & input

struct MessageRule {
    // "all" or an expression evaluating to a list of players
    std::variant<std::string, Expression> target; 
    Expression content;
};

struct InputChoiceRule {
    std::string player;      // qualified_identifier
    Expression prompt;
    Expression choices;
    std::string targetVar;   // variable to store result
    std::optional<Expression> timeout;
};

struct InputTextRule {
    std::string player;
    Expression prompt;
    std::string targetVar;
    std::optional<Expression> timeout;
};

struct InputRangeRule {
    std::string player;
    Expression prompt;
    std::pair<int, int> range; 
    std::string targetVar;
    std::optional<Expression> timeout;
};

struct InputVoteRule {
    // players can be "all" or expression
    std::variant<std::string, Expression> players;
    Expression prompt;
    Expression choices;
    std::string targetVar;
    std::optional<Expression> timeout;
};

// ------------------------------------------

using RuleStructure = std::variant<
    std::monostate,
    ForEach,
    Match,
    Extend,
    Discard,
    MessageRule,
    InputChoiceRule,
    InputTextRule,
    InputRangeRule,
    InputVoteRule
>; //to be visited by RuleExecuter


using ListName = std::string;
using ControlVarName = std::string;
// using ListExpression = Expression;
// using MatchExpression = std::string;
// using MatchCandidate = std::string;
using Variable = std::string; 
using StatementList = std::vector<RuleStructure>;
// using MatchPair = std::pair<MatchCandidate, StatementList>;
// using IntegerExpression = std::string;



/*rule nodes to be visited*/
struct ForEach {
    ListName list_name;
    ControlVarName var_name;
    StatementList statementList;
    ForEach(ListName listname, ControlVarName varname) : list_name(listname), var_name(varname){}
};


// struct Match{
//     MatchExpression expression;
//     std::vector<MatchPair> candidates;
// };


struct Extend{
    ListName list_name;
    Expression expression;
    Extend(ListName listname, ListExpression expression) : list_name(listname), expression(expression){}
};

struct Discard{
    ListName list_name;
    Expression expression;
    Discard(ListName listname, ListExpression expression) : list_name(listname), expression(expression){}
};


//Visitor pattern to be used here
struct RuleExecuter{
    std::shared_ptr<ExpressionEvaluator> evaluator;
    std::shared_ptr<GameState> context;
    RuleExecuter(std::shared_ptr<GameState> new_context);
    void operator()(std::monostate mono);
    void operator()(const ForEach& structure);
    void operator()(const Match& structure);
    void operator()(const Extend& structure);
    void operator()(const Discard& structure);
    // operators for new rules
    void operator()(const MessageRule& structure);
    void operator()(const InputChoiceRule& structure);
    void operator()(const InputTextRule& structure);
    void operator()(const InputRangeRule& structure);
    void operator()(const InputVoteRule& structure);

};

void execute_statement(RuleStructure& structure, RuleExecuter& exec);

