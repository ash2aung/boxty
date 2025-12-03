#pragma once

struct RuleStructure;
struct Expression;

using ListName = std::string;

struct Extend{
    ListName list_name;
    Expression expression;
    Extend(ListName listname, Expression expression) : list_name(listname), expression(expression){}
};

struct Discard{
    ListName list_name;
    Expression expression;
    Discard(ListName listname, Expression expression) : list_name(listname), expression(expression){}
};