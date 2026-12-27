#include "SpecificationTools.h"
#include <algorithm>
#include <set>
#include <stdexcept>
#include "ExpressionEval.h"
#include "ExpressionParser.h"
#include "RuleVisitor.h"

ValueTypeWrapper evaluateLiteral(const Expression& expression) {
    GameState nothing(std::make_shared<const GameSpecification>());
    ExpressionEvaluator eval(nothing);
    return evaluateExpression(expression, eval);
}

std::optional<ConfigVariant> makeConfigItem(const std::string& kind, const std::string& prompt) {
    auto with = [&](auto item) -> std::optional<ConfigVariant> {
        item.prompt = prompt;
        return ConfigVariant(std::move(item));
    };
    if (kind == "integer") return with(IntegerConfig{});
    if (kind == "boolean") return with(BooleanConfig{});
    if (kind == "string") return with(StringConfig{});
    if (kind == "enum") return with(EnumConfig{});
    if (kind == "question-answer") return with(QuestionAnswerConfig{});
    if (kind == "multiple-choice") return with(MultipleChoiceConfig{});
    if (kind == "json") return with(JsonConfig{});
    return std::nullopt;
}

void setConfigDefault(ConfigVariant& item, const ValueTypeWrapper& value) {
    auto wrong = [&](const std::string& expected) {
        throw std::runtime_error("the default should be " + expected + ", not " + ValueTypeWrapper::kindOf(value));
    };
    std::visit(Overload{
        [&](IntegerConfig& c) {
            auto* v = boost::variant2::get_if<int>(&value.value);
            if (!v) return wrong("a whole number");
            if (*v < c.rangeMin || *v > c.rangeMax) throw std::runtime_error("the default is outside the range");
            c.defaultValue = *v;
        },
        [&](BooleanConfig& c) {
            auto* v = boost::variant2::get_if<bool>(&value.value);
            if (!v) return wrong("true or false");
            c.defaultValue = *v;
        },
        [&](StringConfig& c) {
            auto* v = boost::variant2::get_if<std::string>(&value.value);
            if (!v) return wrong("text");
            c.defaultValue = *v;
        },
        [&](EnumConfig& c) {
            auto* v = boost::variant2::get_if<std::string>(&value.value);
            if (!v) return wrong("the name of a choice, in quotes");
            if (!c.choices.contains(*v)) throw std::runtime_error("the default is not one of the choices");
            c.defaultValue = *v;
        },
        [&](auto&) { throw std::runtime_error("uploaded data can't have a default"); }
    }, item);
}

// ---------------------------------------------------------------------------------------------
// checkSpecification
// ---------------------------------------------------------------------------------------------

namespace {

class Checker {
public:
    explicit Checker(const GameSpecification& spec) : spec_(spec) {}

    void run() {
        const auto [fewest, most] = spec_.player_range;
        if (fewest < 0 || most < fewest) problem("the player count is not a valid range");
        if (spec_.perPlayer.fields()->contains("name") || spec_.perAudience.fields()->contains("name")) {
            problem("'name' is always the person's own name, so the game can't define it");
        }

        std::set<std::string> names{"players", "audience", "configuration"};
        for (const auto* section : {&spec_.constants, &spec_.variables}) {
            for (const auto& [name, _] : *section->fields()) {
                if (!names.insert(name).second) problem("'" + name + "' is defined more than once");
            }
        }
        // The settings can also be used without "configuration." in front
        names.insert(spec_.setupConfigOrder.begin(), spec_.setupConfigOrder.end());
        for (const auto& rule : spec_.rules) check(rule, names);

        if (problems_.empty()) return;
        std::string all;
        for (const auto& p : problems_) all += (all.empty() ? "" : "; ") + p;
        throw std::runtime_error(all);
    }

private:
    using Names = std::set<std::string>;

    const GameSpecification& spec_;
    std::set<std::string> problems_;

    void problem(const std::string& message) { problems_.insert(message); }

    void name(const std::string& root, const Names& names) {
        if (!names.contains(root)) problem("nothing is named '" + root + "'");
    }

    void path(const std::string& dotted, const Names& names) {
        name(dotted.substr(0, dotted.find('.')), names);
    }

    void target(const std::string& dotted, const Names& names) {
        path(dotted, names);
        const std::string root = dotted.substr(0, dotted.find('.'));
        const bool isSetting = root == "configuration" || spec_.setupConfigs.contains(root);
        if ((isSetting || spec_.constants.fields()->contains(root)) && !spec_.variables.fields()->contains(root)) {
            problem("rules can't change '" + dotted + "', because it is a constant or a setting");
        }
    }

    void check(const SharedExp& e, const Names& names) { if (e) check(*e, names); }
    void check(const std::optional<Expression>& e, const Names& names) { if (e) check(*e, names); }

    void check(const Expression& e, const Names& names) {
        std::visit(Overload{
            [&](std::monostate) {}, [&](Number) {}, [&](Boolean) {},
            [&](const IdentifierExpression& x) { name(x, names); },
            [&](const CompoundExpression& x) { name(x.exprs.at(0), names); },
            [&](const MemberExpression& x) { check(x.base, names); },
            [&](const NegatedExpression& x) { check(x.base, names); },
            [&](const BooleanExpression& x) { check(x.lefthand, names); check(x.righthand, names); },
            [&](const MathExpression& x) { check(x.lefthand, names); check(x.righthand, names); },
            [&](const StringLiteralExpression& x) { for (const auto& part : x.parsed) check(part, names); },
            [&](const ListLiteralExpression& x) { for (const auto& item : x.items) check(item, names); },
            [&](const MapLiteralExpression& x) { for (const auto& entry : x.entries) check(entry.second, names); },
            [&](const CallingExpression& x) {
                check(x.base_expr, names);
                const auto& args = x.list.base_expr;
                if (x.method_name == "collect" && args.size() == 2) {
                    Names inner = names;
                    if (auto* id = std::get_if<IdentifierExpression>(&args[0]->type)) inner.insert(*id);
                    else problem("collect needs a name as its first argument");
                    check(args[1], inner);
                    return;
                }
                const size_t expected = x.method_name == "size" ? 0 : 1;
                if (x.method_name != "size" && x.method_name != "contains" && x.method_name != "upfrom" &&
                    x.method_name != "collect") problem("there is no function named '" + x.method_name + "'");
                else if (args.size() != expected || x.method_name == "collect") {
                    problem("'" + x.method_name + "' is called with the wrong number of arguments");
                }
                for (const auto& arg : args) check(arg, names);
            }
        }, e.type);
    }

    void check(const Rules& rules, const Names& names) {
        for (const auto& rule : rules) check(*rule, names);
    }

    void check(const Recipients& r, const Names& names) {
        if (r.kind == Recipients::Kind::People) check(r.people, names);
    }

    void loop(const auto& rule, const Names& names) {
        check(rule.expression_, names);
        Names inner = names;
        inner.insert(rule.identifier_);
        check(rule.ruleList_, inner);
    }

    void input(const auto& rule, const Names& names) {
        check(rule.prompt, names);
        check(rule.timeout, names);
        target(rule.targetVar, names);
    }

    void check(const RuleStructure& rule, const Names& names) {
        using namespace ControlStructs;
        std::visit(Overload{
            [&](std::monostate) {},
            [&](const Block& r) { check(r.ruleList_, names); },
            [&](const ForEach& r) { loop(r, names); },
            [&](const ParallelForEach& r) { loop(r, names); },
            [&](const InParallel& r) { check(r.ruleList_, names); },
            [&](const Loop& r) { check(r.loopCondition_, names); check(r.ruleList_, names); },
            [&](const Match& r) {
                check(r.expression_, names);
                check(r.allowed_, names);
                for (const auto& [guard, rules] : r.candidates_) { check(guard, names); check(rules, names); }
            },
            [&](const Timed& r) {
                check(r.duration_, names);
                if (r.flag_) target(*r.flag_, names);
                check(r.ruleList_, names);
            },
            [&](const MessageRule& r) { check(r.target, names); check(r.content, names); },
            [&](const Scores& r) { if (r.keys.empty()) problem("scores needs an attribute to show"); },
            [&](const InputChoiceRule& r) { path(r.player, names); check(r.choices, names); input(r, names); },
            [&](const InputTextRule& r) { path(r.player, names); input(r, names); },
            [&](const InputRangeRule& r) {
                path(r.player, names);
                check(r.lowLabel, names);
                check(r.highLabel, names);
                input(r, names);
            },
            [&](const InputVoteRule& r) { check(r.players, names); check(r.choices, names); input(r, names); },
            [&](const Extend& r) { target(r.list_name, names); check(r.expression, names); },
            [&](const Discard& r) { target(r.list_name, names); check(r.expression, names); },
            [&](const Reverse& r) { target(r.list_name, names); },
            [&](const Shuffle& r) { target(r.list_name, names); },
            [&](const Sort& r) { target(r.list_name, names); },
            [&](const Deal& r) {
                check(r.count, names);
                check(r.source, names);
                if (r.targets != "all") target(r.targets, names);
            },
            [&](const AssignmentRule& r) {
                std::string dotted;
                for (const auto& part : r.identifier) dotted += (dotted.empty() ? "" : ".") + part;
                target(dotted, names);
                check(r.expression, names);
            }
        }, rule.data);
    }
};

} // namespace

void checkSpecification(const GameSpecification& spec) {
    Checker(spec).run();
}
