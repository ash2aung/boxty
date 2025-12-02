#pragma once
#include "ExpressionEval.h"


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