#pragma once
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <variant>
#include <vector>
#include "GameState.h"
#include "ValueType.h"

struct ExpressionEvaluator;
struct Expression;
using SharedExp = std::shared_ptr<Expression>;
using BuiltIn = std::string;
using Number = int;
using Boolean = bool;

struct ArgumentList{
    std::vector<SharedExp> base_expr;
    bool empty = true;
};

// winners.size(), rounds.upfrom(1), list.contains(x), list.collect(name, condition)
struct CallingExpression{
    SharedExp base_expr;
    BuiltIn method_name;
    ArgumentList list;
};

// + - * / %
struct MathExpression{
    SharedExp lefthand;
    SharedExp righthand;
    std::string _operator;
};

struct NegatedExpression{
    SharedExp base;
};

using IdentifierExpression = std::string;

// player.name, players.elements.weapon
struct CompoundExpression{
    std::vector<IdentifierExpression> exprs;
};

// A field of something that isn't a plain name: players.collect(p, p.alive).name
struct MemberExpression{
    SharedExp base;
    std::string member;
};

struct StringLiteralExpression {
    std::string rawText;
    // Each interpolation: (start_position, text between the braces)
    std::vector<std::pair<size_t, std::string>> interpolations;
    // The parsed form of each interpolation, in the same order
    std::vector<SharedExp> parsed;

    StringLiteralExpression() = default;
    StringLiteralExpression(const std::string& text) : rawText(text) {}
};

// || && = != < <= > >=
struct BooleanExpression{
    SharedExp lefthand;
    SharedExp righthand;
    std::string _operator;
};

struct ListLiteralExpression{
    std::vector<SharedExp> items;
};

struct MapLiteralExpression{
    std::vector<std::pair<std::string, SharedExp>> entries;
};

using ExpressionType = std::variant<
    std::monostate,
    Number,
    Boolean,
    CallingExpression,
    IdentifierExpression,
    CompoundExpression,
    StringLiteralExpression,
    BooleanExpression,
    NegatedExpression,
    MathExpression,
    MemberExpression,
    ListLiteralExpression,
    MapLiteralExpression
>; //to be visited by ExpressionEvaluator

struct Expression{
    ExpressionType type;
    Expression() = default;
    Expression(ExpressionType t) : type(std::move(t)){}
};

// Names bound by the rules around the current one, such as `player` inside
// `parallel for player in players`. Each parallel branch has its own scope.
struct Scope {
    std::string name;
    ValueTypeWrapper value;
    std::shared_ptr<const Scope> parent;
};

struct ExpressionEvaluator{
    GameState& context;
    std::shared_ptr<const Scope> scope;

    ExpressionEvaluator(GameState& gs, std::shared_ptr<const Scope> scope = nullptr)
        : context(gs), scope(std::move(scope)) {}

    ValueTypeWrapper lookUp(const std::string& name) const;

    ValueTypeWrapper operator()(const CallingExpression& structure);
    ValueTypeWrapper operator()(const IdentifierExpression& structure);
    ValueTypeWrapper operator()(const CompoundExpression& structure);
    ValueTypeWrapper operator()(const MemberExpression& structure);
    ValueTypeWrapper operator()(const BooleanExpression& structure);
    ValueTypeWrapper operator()(const NegatedExpression& structure);
    ValueTypeWrapper operator()(const MathExpression& structure);
    ValueTypeWrapper operator()(const StringLiteralExpression& structure);
    ValueTypeWrapper operator()(const ListLiteralExpression& structure);
    ValueTypeWrapper operator()(const MapLiteralExpression& structure);
    ValueTypeWrapper operator()(const Number& structure);
    ValueTypeWrapper operator()(const Boolean& structure);
    ValueTypeWrapper operator()(std::monostate mono);

private:
    ValueTypeWrapper collect(const ValueTypeWrapper& callee, const ArgumentList& args);
};

ValueTypeWrapper evaluateExpression(const Expression& expression, ExpressionEvaluator& exec);

// Evaluate, and explain what was found instead when the type is wrong.
bool evaluateBool(const Expression& expression, ExpressionEvaluator& eval);
int evaluateInt(const Expression& expression, ExpressionEvaluator& eval);
ValueList evaluateList(const Expression& expression, ExpressionEvaluator& eval);

// The value of `value.member`. On a list, a field name gives the list of that field from every
// element, `elements` gives the list itself and `size` its length. A field that hasn't been set
// yet reads as empty text.
ValueTypeWrapper memberOf(const ValueTypeWrapper& value, const std::string& member);

// The items of a list. A map becomes a list of { name, value } entries sorted by name, so vote
// counts can be looped over or sorted.
ValueList asList(const ValueTypeWrapper& value);

std::string interpolateString(const StringLiteralExpression& text, ExpressionEvaluator& eval);
