#pragma once

#include <memory>
#include <string>
#include <utility>
#include <vector>
#include <cpp-tree-sitter.h>
#include "GameSpecification.h"

extern "C" {
    const TSLanguage* tree_sitter_socialgaming();
}

// Reads a game written in the .game language and builds its GameSpecification.
// Throws std::runtime_error with a line number when the file isn't valid.
class TreeInterpreter{
public:
    GameSpecification createSpecification(const std::string& filename);
    // The same for a game that is already in memory
    GameSpecification readSpecification(std::string text);

    // Where a game file is. A plain file name is looked up in the specs folder next to the program.
    std::string getGameSpecPath(const std::string& filename) const;
    std::string retrieveFileContent(const std::string& path) const;

    // Parses a file and remembers its text, which the functions below read from
    ts::Tree parseGameSpec(const std::string& path);
    ts::Tree parseText(std::string text);

    std::vector<RuleStructure> parseRules(ts::Node root_node);
    RuleStructure handleRuleTypes(ts::Node parent_node, std::vector<ts::Node> children_nodes);
    Expression buildExpression(ts::Node expressionNode);

    // A map in constants, variables, per-player or per-audience
    ValueTypeWrapper parseSection(ts::Node root_node, const char* section);

private:
    std::string source_code;

    std::string text(ts::Node node) const;
    std::string quotedText(ts::Node node) const;
    std::string qualifiedName(ts::Node node) const;
    std::pair<int, int> range(ts::Node node) const;
    int number(ts::Node node) const;

    void parseConfiguration(GameSpecification& spec, ts::Node root_node);
    ConfigVariant parseConfigItem(ts::Node node);

    Rules parseBody(ts::Node bodyNode);
    Recipients parseRecipients(ts::Node node);
    std::optional<Expression> optionalExpression(ts::Node parent, const char* field);
    Expression field(ts::Node parent, const char* name);
    std::string nameField(ts::Node parent, const char* name) const;

    std::vector<SharedExp> parseList(ts::Node node);
    StringLiteralExpression parseString(ts::Node node);

    void checkSyntax(ts::Node root) const;
    [[noreturn]] void fail(ts::Node node, const std::string& message) const;
};

std::vector<ts::Node> getChildrenNodes(ts::Node parent);
