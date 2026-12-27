#pragma once
#include "ExpressionEval.h"

using QualifiedIdentifier = std::vector<std::string>;

// winner.wins <- winner.wins + 1
struct AssignmentRule{
    QualifiedIdentifier identifier;
    Expression expression;
    AssignmentRule(QualifiedIdentifier qi, Expression expression)
        : identifier(std::move(qi)), expression(std::move(expression)){}
};
