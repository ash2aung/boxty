#include "TreeInterpreter.h"

#include <charconv>
#include <filesystem>
#include <fstream>
#include <functional>
#include <map>
#include <sstream>
#include <stdexcept>
#include <nlohmann/json.hpp>
#include "ExpressionEval.h"
#include "SpecificationTools.h"
#include "whereami.h"

namespace {

SharedExp share(Expression e) { return std::make_shared<Expression>(std::move(e)); }

template <typename T>
Expression wrap(T node) { return Expression(ExpressionType(std::move(node))); }

template <typename T>
RuleStructure rule(T data) { return RuleStructure{RuleStructure::Variant(std::move(data))}; }

std::string_view type(ts::Node node) { return node.getType(); }

constexpr int DEEPEST = 500; // a rule inside a rule is about 3 levels

// The functions below call themselves for every level of the tree, so a tree must not be too deep for
// the stack. This one keeps its own list of what is left to visit.
bool isTooDeep(ts::Node root) {
    std::vector<std::pair<ts::Node, int>> left{{root, 1}};
    while (!left.empty()) {
        const auto [node, depth] = left.back();
        left.pop_back();
        if (depth > DEEPEST) return true;
        for (ts::Node child = node.getNumChildren() ? node.getChild(0) : ts::Node{TSNode{}}; !child.isNull(); child = child.getNextSibling()) {
            left.emplace_back(child, depth + 1);
        }
    }
    return false;
}

bool isUtf8(const std::string& text) {
    try {
        (void)nlohmann::json(text).dump();
        return true;
    } catch (const nlohmann::json::type_error&) {
        return false;
    }
}

} // namespace

std::vector<ts::Node> getChildrenNodes(ts::Node parent){
    std::vector<ts::Node> children;
    for (uint32_t i = 0; i < parent.getNumNamedChildren(); ++i) {
        // A comment can appear anywhere, and never means anything to the game
        if (type(parent.getNamedChild(i)) != "comment") children.push_back(parent.getNamedChild(i));
    }
    return children;
}

// ---------------------------------------------------------------------------------------------
// Files
// ---------------------------------------------------------------------------------------------

std::string TreeInterpreter::getGameSpecPath(const std::string& filename) const {
    namespace fs = std::filesystem;
    if (fs::path(filename).has_parent_path()) return filename;

    const int length = wai_getExecutablePath(nullptr, 0, nullptr);
    if (length <= 0) return filename;
    std::string program(static_cast<size_t>(length), '\0');
    wai_getExecutablePath(program.data(), length, nullptr);
    return (fs::path(program).parent_path() / "resources" / "specs" / filename).string();
}

std::string TreeInterpreter::retrieveFileContent(const std::string& path) const {
    std::ifstream file{path, std::ios::binary};
    if (!file) throw std::runtime_error("Can't open " + path);
    std::ostringstream content;
    content << file.rdbuf();
    return content.str();
}

ts::Tree TreeInterpreter::parseGameSpec(const std::string& path) {
    return parseText(retrieveFileContent(path));
}

ts::Tree TreeInterpreter::parseText(std::string text) {
    // Names and messages go to web clients as JSON, which has to be UTF-8
    if (!isUtf8(text)) throw std::runtime_error("The file isn't UTF-8 text");
    source_code = std::move(text);
    ts::Parser parser{ts::Language{tree_sitter_socialgaming()}};
    ts::Tree tree = parser.parseString(source_code);
    if (isTooDeep(tree.getRootNode())) throw std::runtime_error("The file has too many rules or expressions inside each other");
    checkSyntax(tree.getRootNode());
    return tree;
}

void TreeInterpreter::fail(ts::Node node, const std::string& message) const {
    throw std::runtime_error("Line " + std::to_string(node.getPointRange().start.row + 1) + ": " + message);
}

void TreeInterpreter::checkSyntax(ts::Node root) const {
    if (!root.hasError()) return;
    std::function<void(ts::Node)> findError = [&](ts::Node node) {
        if (node.isMissing()) fail(node, "expected '" + std::string(type(node)) + "'");
        if (type(node) == "ERROR") {
            const std::string found = text(node).substr(0, 40);
            fail(node, "syntax error near '" + found.substr(0, found.find('\n')) + "'");
        }
        for (uint32_t i = 0; i < node.getNumChildren(); ++i) {
            if (node.getChild(i).hasError() || node.getChild(i).isMissing()) findError(node.getChild(i));
        }
    };
    findError(root);
    fail(root, "syntax error");
}

// ---------------------------------------------------------------------------------------------
// Small pieces
// ---------------------------------------------------------------------------------------------

std::string TreeInterpreter::text(ts::Node node) const {
    const auto range = node.getByteRange();
    return source_code.substr(range.start, range.end - range.start);
}

std::string TreeInterpreter::quotedText(ts::Node node) const {
    const std::string quoted = text(node);
    return quoted.substr(1, quoted.size() - 2);
}

int TreeInterpreter::number(ts::Node node) const {
    const std::string digits = text(node);
    int value = 0;
    if (std::from_chars(digits.data(), digits.data() + digits.size(), value).ec != std::errc{}) {
        fail(node, "'" + digits + "' is too large a number");
    }
    return value;
}

std::pair<int, int> TreeInterpreter::range(ts::Node node) const {
    const auto ends = getChildrenNodes(node);
    const std::pair<int, int> result{number(ends.at(0)), number(ends.at(1))};
    if (result.first > result.second) fail(node, "a range needs its smaller number first");
    return result;
}

std::string TreeInterpreter::qualifiedName(ts::Node node) const {
    std::string name;
    for (ts::Node part : getChildrenNodes(node)) name += (name.empty() ? "" : ".") + text(part);
    return name.empty() ? text(node) : name;
}

std::string TreeInterpreter::nameField(ts::Node parent, const char* name) const {
    return qualifiedName(parent.getChildByFieldName(name));
}

Expression TreeInterpreter::field(ts::Node parent, const char* name) {
    return buildExpression(parent.getChildByFieldName(name));
}

std::optional<Expression> TreeInterpreter::optionalExpression(ts::Node parent, const char* name) {
    const ts::Node node = parent.getChildByFieldName(name);
    if (node.isNull()) return std::nullopt;
    return buildExpression(node);
}

// ---------------------------------------------------------------------------------------------
// Expressions
// ---------------------------------------------------------------------------------------------

std::vector<SharedExp> TreeInterpreter::parseList(ts::Node node) {
    // Both list literals and argument lists hold at most one expression_list
    std::vector<SharedExp> items;
    for (ts::Node list : getChildrenNodes(node)) {
        for (ts::Node item : getChildrenNodes(list)) items.push_back(share(buildExpression(item)));
    }
    return items;
}

StringLiteralExpression TreeInterpreter::parseString(ts::Node node) {
    StringLiteralExpression result(quotedText(node));
    const auto start = node.getByteRange().start + 1;
    for (ts::Node part : getChildrenNodes(node)) {
        if (type(part) != "string_interpolation") continue;
        // When there are only spaces before the braces, the parser counts them as part of the interpolation
        const std::string found = text(part);
        const size_t spaces = found.find('{');
        result.interpolations.emplace_back(part.getByteRange().start + spaces - start,
                                           found.substr(spaces + 1, found.size() - spaces - 2));
        result.parsed.push_back(share(field(part, "expression")));
    }
    return result;
}

Expression TreeInterpreter::buildExpression(ts::Node node) {
    if (node.isNull()) throw std::runtime_error("An expression is missing");

    if (type(node) == "number") return wrap(Number{number(node)});
    if (type(node) == "boolean") return wrap(Boolean{text(node) == "true"});
    if (type(node) == "identifier") return wrap(IdentifierExpression(text(node)));
    if (type(node) == "quoted_string") return wrap(parseString(node));
    if (type(node) == "list_literal") return wrap(ListLiteralExpression{parseList(node)});
    if (type(node) == "value_map") {
        MapLiteralExpression map;
        for (ts::Node entry : getChildrenNodes(node)) {
            map.entries.emplace_back(text(entry.getChildByFieldName("key")), share(field(entry, "value")));
        }
        return wrap(std::move(map));
    }
    if (type(node) != "expression") fail(node, "expected an expression, but found " + std::string(type(node)));

    if (ts::Node lhs = node.getChildByFieldName("lhs"); !lhs.isNull()) {
        const std::string op(type(lhs.getNextSibling()));
        SharedExp left = share(buildExpression(lhs));
        SharedExp right = share(field(node, "rhs"));
        if (std::string_view("+-*/%").find(op) != std::string_view::npos) {
            return wrap(MathExpression{left, right, op});
        }
        return wrap(BooleanExpression{left, right, op});
    }

    if (ts::Node operand = node.getChildByFieldName("operand"); !operand.isNull()) {
        Expression inner = buildExpression(operand);
        return type(node.getChild(0)) == "!" ? wrap(NegatedExpression{share(std::move(inner))}) : inner;
    }

    const auto children = getChildrenNodes(node);
    if (ts::Node method = node.getChildByFieldName("builtin"); !method.isNull()) {
        CallingExpression call;
        call.base_expr = share(buildExpression(children.at(0)));
        call.method_name = text(method);
        call.list.base_expr = parseList(children.back());
        call.list.empty = call.list.base_expr.empty();
        return wrap(std::move(call));
    }
    if (ts::Node member = node.getChildByFieldName("identifier"); !member.isNull()) {
        Expression base = buildExpression(children.at(0));
        if (auto* id = std::get_if<IdentifierExpression>(&base.type)) {
            return wrap(CompoundExpression{{*id, text(member)}});
        }
        if (auto* path = std::get_if<CompoundExpression>(&base.type)) {
            path->exprs.push_back(text(member));
            return base;
        }
        return wrap(MemberExpression{share(std::move(base)), text(member)});
    }
    return buildExpression(children.at(0));
}

// ---------------------------------------------------------------------------------------------
// Rules
// ---------------------------------------------------------------------------------------------

Rules TreeInterpreter::parseBody(ts::Node bodyNode) {
    Rules rules;
    for (ts::Node ruleNode : getChildrenNodes(bodyNode)) {
        ts::Node actual = getChildrenNodes(ruleNode).at(0);
        rules.push_back(std::make_shared<RuleStructure>(handleRuleTypes(actual, getChildrenNodes(actual))));
    }
    return rules;
}

Recipients TreeInterpreter::parseRecipients(ts::Node node) {
    const auto children = getChildrenNodes(node);
    if (children.empty()) return Recipients{Recipients::Kind::Everyone, {}};
    return Recipients{Recipients::Kind::People, buildExpression(children[0])};
}

RuleStructure TreeInterpreter::handleRuleTypes(ts::Node node, std::vector<ts::Node> children) {
    using namespace ControlStructs;
    const std::string_view kind = type(node);
    auto body = [&] { return parseBody(node.getChildByFieldName("body")); };

    if (kind == "rule") return handleRuleTypes(children.at(0), getChildrenNodes(children.at(0)));
    if (kind == "body") return rule(Block{parseBody(node)});

    if (kind == "for") return rule(ForEach{field(node, "list"), nameField(node, "element"), body()});
    if (kind == "parallel_for") return rule(ParallelForEach{field(node, "list"), nameField(node, "element"), body()});
    if (kind == "loop") return rule(Loop{share(field(node, "condition")), body()});
    if (kind == "in_parallel") return rule(InParallel{body()});
    if (kind == "match") {
        Match match{share(field(node, "target")), {}};
        for (ts::Node entry : children) {
            if (type(entry) != "match_entry") continue;
            match.candidates_.emplace_back(share(field(entry, "guard")), parseBody(entry.getChildByFieldName("body")));
        }
        return rule(std::move(match));
    }
    if (kind == "timer") {
        Timed timer{field(node, "duration"), Timed::Mode::Track, std::nullopt, body()};
        if (ts::Node mode = node.getChildByFieldName("mode"); !mode.isNull()) {
            timer.mode_ = text(mode) == "exactly" ? Timed::Mode::Exactly : Timed::Mode::AtMost;
        }
        if (!node.getChildByFieldName("flag").isNull()) timer.flag_ = nameField(node, "flag");
        return rule(std::move(timer));
    }

    if (kind == "extend") return rule(Extend{nameField(node, "target"), field(node, "value")});
    if (kind == "discard") return rule(Discard{nameField(node, "source"), field(node, "count")});
    if (kind == "reverse") return rule(Reverse{nameField(node, "target")});
    if (kind == "shuffle") return rule(Shuffle{nameField(node, "target")});
    if (kind == "sort") {
        Sort sort{nameField(node, "target"), std::nullopt};
        if (!node.getChildByFieldName("key").isNull()) sort.key = nameField(node, "key");
        return rule(std::move(sort));
    }
    if (kind == "deal") {
        return rule(Deal{field(node, "count"), text(node.getChildByFieldName("targets")), field(node, "source")});
    }
    if (kind == "assignment") {
        QualifiedIdentifier target;
        for (ts::Node part : getChildrenNodes(node.getChildByFieldName("target"))) target.push_back(text(part));
        return rule(AssignmentRule{std::move(target), field(node, "value")});
    }

    if (kind == "message") {
        return rule(MessageRule{parseRecipients(node.getChildByFieldName("players")), field(node, "content")});
    }
    if (kind == "scores") {
        Scores scores;
        for (ts::Node list : getChildrenNodes(node.getChildByFieldName("keys"))) {
            for (ts::Node key : getChildrenNodes(list)) {
                const std::string name = text(key);
                scores.keys.push_back(name.starts_with('"') ? name.substr(1, name.size() - 2) : name);
            }
        }
        return rule(std::move(scores));
    }

    if (kind == "input_choice") {
        return rule(InputChoiceRule{nameField(node, "player"), field(node, "prompt"), field(node, "choices"),
                                    nameField(node, "target"), optionalExpression(node, "timeout")});
    }
    if (kind == "input_text") {
        return rule(InputTextRule{nameField(node, "player"), field(node, "prompt"),
                                  nameField(node, "target"), optionalExpression(node, "timeout")});
    }
    if (kind == "input_range") {
        // The label fields cover both the keyword and its expression, so take what follows the keyword
        auto label = [&](std::string_view keyword) -> std::optional<Expression> {
            for (uint32_t i = 0; i + 1 < node.getNumChildren(); ++i) {
                if (type(node.getChild(i)) == keyword) return buildExpression(node.getChild(i + 1));
            }
            return std::nullopt;
        };
        return rule(InputRangeRule{nameField(node, "player"), field(node, "prompt"),
                                   range(node.getChildByFieldName("range")), label("low:"), label("high:"),
                                   nameField(node, "target"), optionalExpression(node, "timeout")});
    }
    if (kind == "input_vote") {
        const ts::Node anonymously = node.getChildByFieldName("anonymously");
        return rule(InputVoteRule{parseRecipients(node.getChildByFieldName("players")), !anonymously.isNull(),
                                  field(node, "prompt"), field(node, "choices"),
                                  nameField(node, "target"), optionalExpression(node, "timeout")});
    }
    fail(node, "unknown rule '" + std::string(kind) + "'");
}

std::vector<RuleStructure> TreeInterpreter::parseRules(ts::Node root_node){
    std::vector<RuleStructure> rules;
    const ts::Node body = root_node.getChildByFieldName("rules").getChildByFieldName("body");
    for (const auto& parsed : parseBody(body)) rules.push_back(*parsed);
    return rules;
}

// ---------------------------------------------------------------------------------------------
// Sections
// ---------------------------------------------------------------------------------------------

ValueTypeWrapper TreeInterpreter::parseSection(ts::Node root_node, const char* section) {
    const ts::Node map = root_node.getChildByFieldName(section).getChildByFieldName("map");
    try {
        return evaluateLiteral(buildExpression(map));
    } catch (const std::exception& e) {
        fail(map, e.what());
    }
}

ConfigVariant TreeInterpreter::parseConfigItem(ts::Node node) {
    const ts::Node kindNode = node.getChildByFieldName("kind");
    const std::string kind = text(kindNode);
    auto item = makeConfigItem(kind, quotedText(node.getChildByFieldName("prompt")));
    if (!item) fail(kindNode, "unknown kind of setting '" + kind + "'");

    if (ts::Node rangeNode = node.getChildByFieldName("range"); !rangeNode.isNull()) {
        auto* integer = std::get_if<IntegerConfig>(&*item);
        if (!integer) fail(rangeNode, "only an integer setting can have a range");
        std::tie(integer->rangeMin, integer->rangeMax) = range(rangeNode);
    }
    for (ts::Node child : getChildrenNodes(node)) {
        if (type(child) != "enum_description") continue;
        auto* choice = std::get_if<EnumConfig>(&*item);
        if (!choice) fail(child, "only an enum setting can have choices");
        const std::string name = text(child.getChildByFieldName("name"));
        choice->choices[name] = quotedText(child.getChildByFieldName("description"));
        choice->choiceOrder.push_back(name);
    }
    if (ts::Node defaultNode = node.getChildByFieldName("default"); !defaultNode.isNull()) {
        try {
            setConfigDefault(*item, evaluateLiteral(buildExpression(defaultNode)));
        } catch (const std::exception& e) {
            fail(defaultNode, e.what());
        }
    }
    return *item;
}

void TreeInterpreter::parseConfiguration(GameSpecification& spec, ts::Node root_node) {
    const ts::Node configuration = root_node.getChildByFieldName("configuration");
    spec.name = quotedText(configuration.getChildByFieldName("name"));
    spec.player_range = range(configuration.getChildByFieldName("player_range"));
    spec.audience = text(configuration.getChildByFieldName("has_audience")) == "true";
    for (ts::Node node : getChildrenNodes(configuration)) {
        if (type(node) != "setup_rule") continue;
        const std::string name = text(node.getChildByFieldName("name"));
        if (!spec.setupConfigs.emplace(name, parseConfigItem(node)).second) {
            fail(node, "the setting '" + name + "' appears twice");
        }
        spec.setupConfigOrder.push_back(name);
    }
}

GameSpecification TreeInterpreter::createSpecification(const std::string& filename) {
    return readSpecification(retrieveFileContent(getGameSpecPath(filename)));
}

GameSpecification TreeInterpreter::readSpecification(std::string text) {
    const ts::Tree tree = parseText(std::move(text));
    const ts::Node root = tree.getRootNode();
    GameSpecification spec;
    parseConfiguration(spec, root);
    spec.constants = parseSection(root, "constants");
    spec.variables = parseSection(root, "variables");
    spec.perPlayer = parseSection(root, "per_player");
    spec.perAudience = parseSection(root, "per_audience");
    spec.rules = parseRules(root);
    return spec;
}
