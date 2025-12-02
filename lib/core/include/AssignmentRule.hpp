#pragma once

struct RuleStructure;
struct Expression;
using QualifiedIdentifier = std::vector<std::string>;

struct AssignmentRule{
    QualifiedIdentifier identifier;
    Expression expression;
    AssignmentRule(QualifiedIdentifier qi, Expression expression) : identifier(qi), expression(expression){}
};

