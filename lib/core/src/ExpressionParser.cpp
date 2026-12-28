#include "ExpressionParser.h"
#include <array>
#include <cctype>
#include <charconv>
#include <stdexcept>

namespace {

SharedExp share(Expression e) { return std::make_shared<Expression>(std::move(e)); }

bool isNameStart(char c) { return std::isalpha(static_cast<unsigned char>(c)) || c == '_'; }
bool isNameChar(char c) { return std::isalnum(static_cast<unsigned char>(c)) || c == '_'; }

class Parser {
public:
    explicit Parser(std::string_view text) : text_(text) {}

    Expression whole() {
        Expression e = either();
        skipSpace();
        if (at_ != text_.size()) fail("unexpected '" + std::string(1, text_[at_]) + "'");
        return e;
    }

private:
    std::string_view text_;
    size_t at_ = 0;
    int depth_ = 0;
    int links_ = 0;

    [[noreturn]] void fail(const std::string& why) const {
        throw std::runtime_error("Can't read \"" + std::string(text_) + "\": " + why);
    }

    // "1 + 1 + 1" is a tree with one level for each sign, and evaluating it takes stack for each level
    void addLink() {
        if (++links_ > 500) fail("it is too long");
    }

    void skipSpace() {
        while (at_ < text_.size() && std::isspace(static_cast<unsigned char>(text_[at_]))) ++at_;
    }

    bool take(std::string_view token) {
        skipSpace();
        if (text_.substr(at_, token.size()) != token) return false;
        at_ += token.size();
        return true;
    }

    void need(std::string_view token) {
        if (!take(token)) fail("expected '" + std::string(token) + "'");
    }

    template <typename Node>
    Expression binary(Expression left, Expression right, std::string op) {
        addLink();
        Node node;
        node.lefthand = share(std::move(left));
        node.righthand = share(std::move(right));
        node._operator = std::move(op);
        return Expression(ExpressionType(std::move(node)));
    }

    Expression either() {
        if (++depth_ > 100) fail("it is nested too deeply");
        Expression left = both();
        while (take("||")) left = binary<BooleanExpression>(std::move(left), both(), "||");
        --depth_;
        return left;
    }

    Expression both() {
        Expression left = equality();
        while (take("&&")) left = binary<BooleanExpression>(std::move(left), equality(), "&&");
        return left;
    }

    Expression equality() {
        Expression left = comparison();
        for (;;) {
            if (take("!=")) left = binary<BooleanExpression>(std::move(left), comparison(), "!=");
            else if (take("==") || take("=")) left = binary<BooleanExpression>(std::move(left), comparison(), "=");
            else return left;
        }
    }

    Expression comparison() {
        static constexpr std::array<std::string_view, 4> ops{"<=", ">=", "<", ">"};
        return chain<BooleanExpression>(ops, &Parser::sum);
    }

    Expression sum() {
        static constexpr std::array<std::string_view, 2> ops{"+", "-"};
        return chain<MathExpression>(ops, &Parser::product);
    }

    Expression product() {
        static constexpr std::array<std::string_view, 3> ops{"*", "/", "%"};
        return chain<MathExpression>(ops, &Parser::unary);
    }

    template <typename Node, size_t N>
    Expression chain(const std::array<std::string_view, N>& ops, Expression (Parser::*next)()) {
        Expression left = (this->*next)();
        for (bool found = true; found;) {
            found = false;
            for (auto op : ops) {
                if (!take(op)) continue;
                left = binary<Node>(std::move(left), (this->*next)(), std::string(op));
                found = true;
                break;
            }
        }
        return left;
    }

    Expression unary() {
        if (++depth_ > 100) fail("it is nested too deeply");
        Expression result = [&] {
            if (take("!")) return Expression(ExpressionType(NegatedExpression{share(unary())}));
            if (take("-")) return binary<MathExpression>(Expression(ExpressionType(Number{0})), unary(), "-");
            return postfix();
        }();
        --depth_;
        return result;
    }

    std::string name() {
        skipSpace();
        if (at_ >= text_.size() || !isNameStart(text_[at_])) fail("expected a name");
        const size_t start = at_;
        while (at_ < text_.size() && isNameChar(text_[at_])) ++at_;
        return std::string(text_.substr(start, at_ - start));
    }

    Expression postfix() {
        Expression base = primary();
        while (take(".")) {
            addLink();
            std::string member = name();
            if (take("(")) {
                CallingExpression call;
                call.base_expr = share(std::move(base));
                call.method_name = std::move(member);
                while (!take(")")) {
                    call.list.base_expr.push_back(share(either()));
                    if (!take(",")) { need(")"); break; }
                }
                call.list.empty = call.list.base_expr.empty();
                base = Expression(ExpressionType(std::move(call)));
            } else if (auto* id = std::get_if<IdentifierExpression>(&base.type)) {
                base = Expression(ExpressionType(CompoundExpression{{*id, std::move(member)}}));
            } else if (auto* path = std::get_if<CompoundExpression>(&base.type)) {
                path->exprs.push_back(std::move(member));
            } else {
                base = Expression(ExpressionType(MemberExpression{share(std::move(base)), std::move(member)}));
            }
        }
        return base;
    }

    Expression primary() {
        skipSpace();
        if (at_ >= text_.size()) fail("it ends too early");
        const char c = text_[at_];
        if (take("(")) {
            Expression inner = either();
            need(")");
            return inner;
        }
        if (take("[")) {
            ListLiteralExpression list;
            while (!take("]")) {
                list.items.push_back(share(either()));
                if (!take(",")) { need("]"); break; }
            }
            return Expression(ExpressionType(std::move(list)));
        }
        if (c == '"' || c == '\'') {
            const size_t end = text_.find(c, at_ + 1);
            if (end == std::string_view::npos) fail("a quote is never closed");
            std::string inside(text_.substr(at_ + 1, end - at_ - 1));
            at_ = end + 1;
            return Expression(ExpressionType(parseTemplate(inside)));
        }
        if (std::isdigit(static_cast<unsigned char>(c))) {
            int number = 0;
            auto [end, error] = std::from_chars(text_.data() + at_, text_.data() + text_.size(), number);
            if (error != std::errc{}) fail("a number is too large");
            at_ = end - text_.data();
            return Expression(ExpressionType(Number{number}));
        }
        std::string word = name();
        if (word == "true") return Expression(ExpressionType(Boolean{true}));
        if (word == "false") return Expression(ExpressionType(Boolean{false}));
        return Expression(ExpressionType(IdentifierExpression(std::move(word))));
    }
};

} // namespace

Expression parseExpression(std::string_view text) {
    return Parser(text).whole();
}

StringLiteralExpression parseTemplate(const std::string& text) {
    StringLiteralExpression result(text);
    for (size_t i = 0; i < text.size(); ++i) {
        const char c = text[i];
        if (c != '{' && c != '}') continue;
        if (i + 1 < text.size() && text[i + 1] == c) { ++i; continue; }
        const size_t end = c == '{' ? text.find('}', i) : std::string::npos;
        if (end == std::string::npos) {
            throw std::runtime_error("Unmatched '" + std::string(1, c) + "' in \"" + text + "\"");
        }
        std::string source = text.substr(i + 1, end - i - 1);
        result.parsed.push_back(share(parseExpression(source)));
        result.interpolations.emplace_back(i, std::move(source));
        i = end;
    }
    return result;
}

std::vector<std::string> parseQualifiedName(const std::string& text) {
    Expression e = parseExpression(text);
    if (auto* id = std::get_if<IdentifierExpression>(&e.type)) return {*id};
    if (auto* path = std::get_if<CompoundExpression>(&e.type)) return path->exprs;
    throw std::runtime_error("\"" + text + "\" should be the name of a variable");
}
