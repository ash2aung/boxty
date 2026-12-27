#pragma once
#include <optional>
#include <string>
#include "ExpressionEval.h"

// The dotted name of a list that a rule changes, such as "winners" or "player.hand"
using ListName = std::string;

struct Extend{
    ListName list_name;
    Expression expression;
    Extend(ListName listname, Expression expression) : list_name(std::move(listname)), expression(std::move(expression)){}
};

struct Discard{
    ListName list_name;
    Expression expression;
    Discard(ListName listname, Expression expression) : list_name(std::move(listname)), expression(std::move(expression)){}
};

struct Reverse{
    ListName list_name;
};

struct Shuffle{
    ListName list_name;
};

struct Sort{
    ListName list_name;
    std::optional<std::string> key;
};

/*
    Takes `count` elements from the front of the source for each target, one at a time in turn.
    A target is either a list ("player.hand", "players.hand") or people ("all", "players").
    People are dealt into their own list that has the same name as the source.
*/
struct Deal{
    Expression count;
    std::string targets;
    Expression source;
};
