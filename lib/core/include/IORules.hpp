#pragma once
#include <optional>
#include <string>
#include <utility>
#include "ExpressionEval.h"

// Who a message or a vote is for
struct Recipients {
    enum class Kind {
        Everyone,   // the main screen, every player and the audience
        MainScreen, // only the shared screen
        People      // whoever the expression gives
    } kind = Kind::Everyone;
    Expression people;
};

struct MessageRule {
    Recipients target;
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
    std::optional<Expression> lowLabel;
    std::optional<Expression> highLabel;
    std::string targetVar;
    std::optional<Expression> timeout;
};

// The target becomes a map from each choice to its number of votes
struct InputVoteRule {
    Recipients players;
    bool anonymous = false; // when false, the main screen shows who voted for what
    Expression prompt;
    Expression choices;
    std::string targetVar;
    std::optional<Expression> timeout;
};
