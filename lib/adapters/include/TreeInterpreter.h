#pragma once

#include <cstdlib>
#include <cpp-tree-sitter.h>
#include <string>
#include <cassert>
#include <cstdio>
#include <memory>
#include <fstream>
#include <iostream>
#include <ostream>
#include <vector>
#include <unordered_map>
#include <map>
#include "whereami.h"
#include "GameSpecification.h"
#include "Rule.h"
// #include "RuleVisitor.h"


// constants used to access children of different node types
const int forIdentifierChildID          = 0;
const int forExpressionChildID          = 1;
const int forRulesChildID               = 2;

const int matchEntryExpressionChildID   = 0;
const int matchEntryCandidatesChildID   = 1;

const int whileExpressionChildID        = 0;
const int whileRulesChildID             = 1;

extern "C" {
    const TSLanguage* tree_sitter_socialgaming();
}

// using ExpressionTypeHandler = std::function<ExpressionType(ts::Node, std::string)>;
// using ExpressionTypeHandlerMap = std::unordered_map<ExprType, ExpressionTypeHandler>;

class TreeInterpreter{
    
public:
    
    void interactWithTree(ts::Node node);
    void debugRule(ts::Node ruleNode);
    TreeInterpreter();
    
    GameSpecification createSpecification(std::string filename);

    ts::Tree parseGameSpec(std::string& path);
    void setRockPaperScissorsSpecificationProperties(ts::Node root_node);
    std::string getGameSpecPath(std::string filename);
    std::string retrieveFileContent(std::string& path);
    void setVariables(GameSpecification& specs);
    void InterpretRules(ts::Node node);
    Rule* createRules(ts::Node parent, std::vector<ts::Node> &children);
    std::vector<std::string_view> nodesToTypes(std::vector<ts::Node> &list);
    std::vector<std::string>  nodesToLex(std::vector<ts::Node> &list);
    //  public for testing
    std::string extractStringValue(ts::Node node, std::string& source);
    int extractIntValue(ts::Node node, std::string& source);
    bool extractBoolValue(ts::Node node, std::string& source);
    std::pair<int, int> extractRangeTuple(ts::Node node, std::string& source);

    IntegerConfig parseIntegerConfig(ts::Node node, std::string& source);
    BooleanConfig parseBooleanConfig(ts::Node node, std::string& source);
    StringConfig parseStringConfig(ts::Node node, std::string& source);
    ConfigVariant parseConfigItem(ts::Node itemNode, std::string& source);
    EnumConfig parseEnumConfig(ts::Node node, std::string& source);
    QuestionAnswerConfig parseQuestionAnswerConfig(ts::Node node, std::string& source);
    MultipleChoiceConfig parseMultipleChoiceConfig(ts::Node node, std::string& source);
    JsonConfig parseJsonConfig(ts::Node node, std::string& source);
    
    ValueTypeWrapper WalkTreeFromStartingNode(ts::Node node);
    ValueTypeWrapper parseConstants(ts::Node root_node);
    ValueTypeWrapper parseVariables(ts::Node variables_node);
    ValueTypeWrapper parsePerPlayer(ts::Node per_player_node);
    ValueTypeWrapper parsePerAudience(ts::Node per_audience_node);
    std::vector<RuleStructure> parseRules(ts::Node root_node);


    // Control Structure parsing
    std::vector<std::shared_ptr<RuleStructure>> 
    parseControlStructuresBody(ts::Node bodyNode);

    std::vector<MatchPair>
    parseMatchCandidates(ts::Node matchEntryNode);

    std::vector<std::shared_ptr<RuleStructure>>
    parseLoopBody(ts::Node bodyNode);

    ParallelRules
    parseParallelBody(ts::Node bodyNode);

    // Control Structure handling
    RuleStructure 
    handleForEach(ts::Node parent_node, std::vector<ts::Node> children_nodes);

    RuleStructure 
    handleMatch(ts::Node parent_node, std::vector<ts::Node> children_nodes);
    
    RuleStructure 
    handleLoop(ts::Node parent_node, std::vector<ts::Node> children_nodes);
    
    RuleStructure 
    handleParallelForEach(ts::Node parent_node, std::vector<ts::Node> children_nodes);
    
    RuleStructure
    handleAssignmentRule(ts::Node parent_node, std::vector<ts::Node> children_nodes);

    QualifiedIdentifier 
    handleQualifiedIdentifier(ts::Node node);

    RuleStructure handleRuleTypes(ts::Node parent_node, std::vector<ts::Node> children_nodes);
    RuleStructure InterpretRules(ts::Node node, bool isRule);
    void showExpression(ts::Node expr_node);
    
    // parsing methods for message and input rules
    RuleStructure parseMessage(ts::Node node);
    RuleStructure parseInput(ts::Node node);


    
    Expression buildExpression(ts::Node expr_node);
    ExpressionType handleExpressionType(ExprType exprType, ts::Node expr_node);
    ExprType getExpressionType(ts::Node expressionNode);

    ArgumentList handleArgumentList(ts::Node parent);
    ExpressionType handleIdentifierExpression(ts::Node parent);
    ExpressionType handleCallExpression(ts::Node parent);
    ExpressionType handleCompoundExpression(ts::Node parent);
    ExpressionType handleBooleanExpression(ts::Node parent);
    ExpressionType handleNegatedExpression(ts::Node parent);
    ExpressionType handleMathExpression(ts::Node parent);
    ExpressionType handleNumber(ts::Node parent);
    ExpressionType handleBoolean(ts::Node parent);
    ExpressionType handleStringLiteralExpression(ts::Node parent); 
    std::vector<IdentifierExpression> handleHelperCompoundExpression(ts::Node expressionNode);


    void
    printControlStructureRuleInternals(std::shared_ptr<RuleStructure> rule, int indentLevel);

    void
    printExpression(const std::shared_ptr<Expression>& expr);

private:
    GameSpecification game_spec;
    std::string source_code;
    ts::Tree* ast;
    ts::Node* astRoot;


    void parseConfiguration(ts::Node root_node);
    void parseSetupSection(GameSpecification& specs, ts::Node setupNode, std::string& source);

    ts::Node findChildByNodeType(ts::Node parent, const std::string& nodeType);
    ts::Node findMapValueByKey(ts::Node parent, const std::string& keyName, std::string& source);

    std::unordered_map<std::string, std::string> extractChoicesMap(ts::Node node, std::string& source);
    
    // Helper for recursive string processing
    void processStringSegments(ts::Node repeatNode, std::ostringstream& oss, 
                              std::vector<std::pair<size_t, std::string>>& interpolations,
                              size_t& currentPosition);
};

std::string lexicalLeafRetrieval(ts::Node node, std::string &source);
std::vector<ts::Node> getChildrenNodes(ts::Node parent);