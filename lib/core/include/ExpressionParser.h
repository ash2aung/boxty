#pragma once
#include <string>
#include <string_view>
#include "ExpressionEval.h"

// Parses an expression written as text, such as "players.elements.weapon.contains(weapon.name)".
// JSON games write every expression this way, and both kinds of game use it inside the braces of
// a message. Accepts `=` and `==`, and list attributes with or without parentheses.
// Throws std::runtime_error that quotes the expression when it can't be read.
Expression parseExpression(std::string_view text);

// Turns text such as "Round {round}" into an expression that fills in the braces.
// Double braces stand for a literal brace.
StringLiteralExpression parseTemplate(const std::string& text);

// Splits a dotted name such as "player.weapon" into its parts, and rejects anything else.
std::vector<std::string> parseQualifiedName(const std::string& text);
