#include "ExpressionEval.h"
#include "ExpressionParser.h"
#include <algorithm>
#include <climits>
#include <stdexcept>

namespace {

constexpr int LONGEST_COUNT = 100000; // `upfrom` builds a list, so keep it to a sane length

[[noreturn]] void fail(const std::string& message) { throw std::runtime_error(message); }

std::optional<double> numeric(const ValueTypeWrapper& v) {
    if (auto* i = boost::variant2::get_if<int>(&v.value)) return *i;
    if (auto* d = boost::variant2::get_if<double>(&v.value)) return *d;
    return std::nullopt;
}

bool toBool(const ValueTypeWrapper& v, const std::string& where) {
    if (auto* b = boost::variant2::get_if<bool>(&v.value)) return *b;
    fail(where + " needs true or false, but got " + ValueTypeWrapper::kindOf(v));
}

int toInt(const ValueTypeWrapper& v, const std::string& where) {
    if (auto* i = boost::variant2::get_if<int>(&v.value)) return *i;
    fail(where + " needs a whole number, but got " + ValueTypeWrapper::kindOf(v));
}

ValueTypeWrapper wholeNumber(long long v) {
    if (v < INT_MIN || v > INT_MAX) fail("A calculation went out of range");
    return ValueTypeWrapper(static_cast<int>(v));
}

std::string unescapeBraces(std::string_view raw) {
    std::string out;
    for (size_t i = 0; i < raw.size(); ++i) {
        out += raw[i];
        if ((raw[i] == '{' || raw[i] == '}') && i + 1 < raw.size() && raw[i + 1] == raw[i]) ++i;
    }
    return out;
}

} // namespace

ValueTypeWrapper evaluateExpression(const Expression& expression, ExpressionEvaluator& exec){
    return std::visit(exec, expression.type);
}

bool evaluateBool(const Expression& expression, ExpressionEvaluator& eval) {
    return toBool(evaluateExpression(expression, eval), "A condition");
}

int evaluateInt(const Expression& expression, ExpressionEvaluator& eval) {
    return toInt(evaluateExpression(expression, eval), "This rule");
}

ValueList evaluateList(const Expression& expression, ExpressionEvaluator& eval) {
    return asList(evaluateExpression(expression, eval));
}

ValueList asList(const ValueTypeWrapper& value) {
    if (auto* list = value.items()) return *list;
    if (auto* map = value.fields(); map && !value.isPerson()) {
        ValueList entries;
        for (const auto& [name, entry] : *map) {
            ValueMap pair;
            pair["name"] = ValueTypeWrapper(name);
            pair["value"] = entry;
            entries.emplace_back(ValueTypeWrapper(ValueType(std::move(pair))));
        }
        std::sort(entries.begin(), entries.end(), [](const auto& a, const auto& b) {
            return ValueTypeWrapper::lessThan(a.get().at("name"), b.get().at("name"));
        });
        return entries;
    }
    fail("Expected a list, but got " + ValueTypeWrapper::kindOf(value));
}

ValueTypeWrapper memberOf(const ValueTypeWrapper& value, const std::string& member) {
    if (auto* list = value.items()) {
        if (member == "elements") return value;
        if (member == "size") return ValueTypeWrapper(static_cast<int>(list->size()));
        ValueList found;
        for (const auto& item : *list) {
            const ValueMap* fields = item.get().fields();
            if (!fields) fail("'." + member + "' needs a list of maps or people");
            if (auto it = fields->find(member); it != fields->end()) found.push_back(it->second);
        }
        return ValueTypeWrapper(ValueType(std::move(found)));
    }
    if (auto* fields = value.fields()) {
        if (auto it = fields->find(member); it != fields->end()) return it->second.get();
        if (!value.isPerson() && member == "size") return ValueTypeWrapper(static_cast<int>(fields->size()));
        if (!value.isPerson() && member == "elements") return ValueTypeWrapper(ValueType(asList(value)));
        return ValueTypeWrapper(std::string{});
    }
    fail("'." + member + "' can't be read from " + ValueTypeWrapper::kindOf(value));
}

ValueTypeWrapper ExpressionEvaluator::lookUp(const std::string& name) const {
    for (const Scope* s = scope.get(); s; s = s->parent.get()) {
        if (s->name == name) return s->value;
    }
    return context[name];
}

ValueTypeWrapper ExpressionEvaluator::operator()(std::monostate){
    return ValueTypeWrapper();
}

ValueTypeWrapper ExpressionEvaluator::operator()(const Number& structure){
    return ValueTypeWrapper(structure);
}

ValueTypeWrapper ExpressionEvaluator::operator()(const Boolean& structure){
    return ValueTypeWrapper(structure);
}

ValueTypeWrapper ExpressionEvaluator::operator()(const IdentifierExpression& structure){
    return lookUp(structure);
}

ValueTypeWrapper ExpressionEvaluator::operator()(const CompoundExpression& structure){
    ValueTypeWrapper current = lookUp(structure.exprs.at(0));
    for (size_t i = 1; i < structure.exprs.size(); ++i) {
        current = memberOf(current, structure.exprs[i]);
    }
    return current;
}

ValueTypeWrapper ExpressionEvaluator::operator()(const MemberExpression& structure){
    return memberOf(evaluateExpression(*structure.base, *this), structure.member);
}

ValueTypeWrapper ExpressionEvaluator::operator()(const NegatedExpression& structure){
    return ValueTypeWrapper(!toBool(evaluateExpression(*structure.base, *this), "'!'"));
}

ValueTypeWrapper ExpressionEvaluator::operator()(const BooleanExpression& structure){
    const std::string& op = structure._operator;
    const ValueTypeWrapper left = evaluateExpression(*structure.lefthand, *this);

    // The right side is only looked at when the left side doesn't settle it.
    if (op == "||" || op == "&&") {
        const bool settles = op == "||";
        if (toBool(left, "'" + op + "'") == settles) return ValueTypeWrapper(settles);
        return ValueTypeWrapper(toBool(evaluateExpression(*structure.righthand, *this), "'" + op + "'"));
    }

    const ValueTypeWrapper right = evaluateExpression(*structure.righthand, *this);
    if (op == "=" || op == "==") return ValueTypeWrapper(ValueTypeWrapper::equals(left, right));
    if (op == "!=") return ValueTypeWrapper(!ValueTypeWrapper::equals(left, right));

    const bool bothNumbers = numeric(left) && numeric(right);
    if (!bothNumbers && left.value.index() != right.value.index()) {
        fail("Can't compare " + ValueTypeWrapper::kindOf(left) + " with " + ValueTypeWrapper::kindOf(right));
    }
    if (op == "<") return ValueTypeWrapper(ValueTypeWrapper::lessThan(left, right));
    if (op == ">") return ValueTypeWrapper(ValueTypeWrapper::lessThan(right, left));
    if (op == "<=") return ValueTypeWrapper(!ValueTypeWrapper::lessThan(right, left));
    if (op == ">=") return ValueTypeWrapper(!ValueTypeWrapper::lessThan(left, right));
    fail("Unknown operator '" + op + "'");
}

ValueTypeWrapper ExpressionEvaluator::operator()(const MathExpression& structure){
    const std::string& op = structure._operator;
    const ValueTypeWrapper left = evaluateExpression(*structure.lefthand, *this);
    const ValueTypeWrapper right = evaluateExpression(*structure.righthand, *this);

    const auto* a = boost::variant2::get_if<int>(&left.value);
    const auto* b = boost::variant2::get_if<int>(&right.value);
    if (a && b) {
        const long long x = *a, y = *b;
        if (op == "+") return wholeNumber(x + y);
        if (op == "-") return wholeNumber(x - y);
        if (op == "*") return wholeNumber(x * y);
        if (y == 0) fail("Can't divide by zero");
        if (op == "/") return wholeNumber(x / y);
        if (op == "%") return wholeNumber(x % y);
    }

    const auto x = numeric(left), y = numeric(right);
    if (x && y && op != "%") {
        if (op == "+") return ValueTypeWrapper(*x + *y);
        if (op == "-") return ValueTypeWrapper(*x - *y);
        if (op == "*") return ValueTypeWrapper(*x * *y);
        if (*y == 0) fail("Can't divide by zero");
        return ValueTypeWrapper(*x / *y);
    }
    fail("'" + op + "' needs two numbers, but got " + ValueTypeWrapper::kindOf(left) +
         " and " + ValueTypeWrapper::kindOf(right));
}

// list.collect(player, player.weapon = weapon.beats)
ValueTypeWrapper ExpressionEvaluator::collect(const ValueTypeWrapper& callee, const ArgumentList& args) {
    const auto* name = args.base_expr.size() == 2
        ? std::get_if<IdentifierExpression>(&args.base_expr[0]->type) : nullptr;
    if (!name) fail("collect needs a name and a condition, such as collect(player, player.alive)");

    ValueList kept;
    for (const auto& item : asList(callee)) {
        ExpressionEvaluator inner(context, std::make_shared<Scope>(Scope{*name, item.get(), scope}));
        if (evaluateBool(*args.base_expr[1], inner)) kept.push_back(item);
    }
    return ValueTypeWrapper(ValueType(std::move(kept)));
}

ValueTypeWrapper ExpressionEvaluator::operator()(const CallingExpression& structure){
    const ValueTypeWrapper callee = evaluateExpression(*structure.base_expr, *this);
    const BuiltIn& method = structure.method_name;

    if (method == "collect") return collect(callee, structure.list);

    std::vector<ValueTypeWrapper> args;
    for (const auto& arg : structure.list.base_expr) args.push_back(evaluateExpression(*arg, *this));

    if (method == "size" && args.empty()) return ValueTypeWrapper(static_cast<int>(asList(callee).size()));

    if (args.size() != 1) fail("'" + method + "' was called with the wrong number of arguments");
    if (method == "contains") {
        const ValueList list = asList(callee);
        return ValueTypeWrapper(std::any_of(list.begin(), list.end(), [&](const auto& item) {
            return ValueTypeWrapper::equals(item.get(), args[0]);
        }));
    }
    if (method == "upfrom") {
        const int first = toInt(args[0], "upfrom");
        const int last = toInt(callee, "upfrom");
        if (static_cast<long long>(last) - first >= LONGEST_COUNT) fail("upfrom would count too far");
        ValueList numbers;
        // Wider than the numbers it counts, so it can pass the largest one and stop
        for (long long n = first; n <= last; ++n) numbers.emplace_back(ValueTypeWrapper(static_cast<int>(n)));
        return ValueTypeWrapper(ValueType(std::move(numbers)));
    }
    fail("Unknown function '" + method + "'");
}

ValueTypeWrapper ExpressionEvaluator::operator()(const ListLiteralExpression& structure){
    ValueList list;
    for (const auto& item : structure.items) list.emplace_back(evaluateExpression(*item, *this));
    return ValueTypeWrapper(ValueType(std::move(list)));
}

ValueTypeWrapper ExpressionEvaluator::operator()(const MapLiteralExpression& structure){
    ValueMap map;
    for (const auto& [key, item] : structure.entries) map[key] = evaluateExpression(*item, *this);
    return ValueTypeWrapper(ValueType(std::move(map)));
}

ValueTypeWrapper ExpressionEvaluator::operator()(const StringLiteralExpression& structure){
    return ValueTypeWrapper(interpolateString(structure, *this));
}

std::string interpolateString(const StringLiteralExpression& text, ExpressionEvaluator& eval) {
    const std::string& raw = text.rawText;
    std::string result;
    size_t cursor = 0;
    for (size_t i = 0; i < text.interpolations.size(); ++i) {
        const auto& [position, source] = text.interpolations[i];
        const std::string placeholder = "{" + source + "}";
        const size_t at = raw.find(placeholder, std::max(position, cursor));
        if (at == std::string::npos) fail("Could not find " + placeholder + " in \"" + raw + "\"");
        result += unescapeBraces(std::string_view(raw).substr(cursor, at - cursor));
        const SharedExp parsed = i < text.parsed.size() ? text.parsed[i]
            : std::make_shared<Expression>(parseExpression(source));
        result += ValueTypeWrapper::toDisplay(evaluateExpression(*parsed, eval));
        cursor = at + placeholder.size();
    }
    return result + unescapeBraces(std::string_view(raw).substr(cursor));
}
