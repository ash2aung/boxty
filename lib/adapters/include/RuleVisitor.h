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

/*expression nodes to be visited*/
enum ExprType {
  CALLING_EXPR,
  IDENTIFIER_EXPR,
  COMPOUND_EXPR,
  NONE
};

struct Expression; 
using BuiltIn = std::string;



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


using RuleStructure = std::variant<
    std::monostate,
    ForEach
>; //to be visited by RuleExecuter



using ExpressionType = std::variant<
    std::monostate,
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
    Expression expr;
    Discard(Expression new_expr, ListName new_name) : expr(new_expr), list_name(new_name){}
};



struct MockGameState{
    MockGameState(const ValueTypeWrapper& c);
    ValueTypeWrapper constants;
    ValueTypeWrapper state;
    ValueTypeWrapper& operator[](std::string key);
};


//Visitor pattern to be used here
struct RuleExecuter{
    ExpressionEvaluator* evaluator;
    MockGameState context;
    RuleExecuter(ValueTypeWrapper new_context) : context(new_context){}
    void operator()(std::monostate mono);
    void operator()(const ForEach& structure);
    // void operator()(const Match& structure);
    // void operator()(const Extend& structure);
    
};




struct ExpressionEvaluator{
    // ExpressionEvaluator
    std::shared_ptr<MockGameState> context;
    ExpressionEvaluator(MockGameState& gs);
    ValueTypeWrapper operator()(const CallingExpression& structure);
    ValueTypeWrapper operator()(const IdentifierExpression& structure);
    ValueTypeWrapper operator()(const CompoundExpression& structure);
    ValueTypeWrapper operator()(const ArgumentListExpression& structure);
    ValueTypeWrapper operator()(std::monostate mono);
};

void execute_statement(RuleStructure& structure, RuleExecuter& exec);
ValueTypeWrapper evaluateExpression(Expression expression, ExpressionEvaluator& exec);
