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

extern "C" {
    const TSLanguage* tree_sitter_socialgaming();
}

class TreeInterpreter{
public:
    void interactWithTree(ts::Node node, std::string& source);
    TreeInterpreter();
    GameSpecification createSpecification(std::string filename);
    ValueTypeWrapper retrieveConstants(ts::Node node, std::string& source);
    ts::Tree parseGameSpec(std::string& path);
    void setSpecificationProperties(GameSpecification& specs, ts::Node node, std::string& source);
    std::string getGameSpecPath(std::string filename);
    std::string retrieveFileContent(std::string& path);
    void setVariables(GameSpecification& specs);
    void setConstants(GameSpecification& specs);
private:
    //abstract syntax tree
    ts::Tree* ast;
    ts::Node* astRoot;
        
    void parseConfiguration(GameSpecification& specs, ts::Node configNode, std::string& source);
    void parseSetupSection(GameSpecification& specs, ts::Node setupNode, std::string& source);
    
    // Individual parsers
    ConfigVariant parseConfigItem(ts::Node itemNode, std::string& source);
    IntegerConfig parseIntegerConfig(ts::Node node, std::string& source);
    BooleanConfig parseBooleanConfig(ts::Node node, std::string& source);
    StringConfig parseStringConfig(ts::Node node, std::string& source);
    EnumConfig parseEnumConfig(ts::Node node, std::string& source);
    QuestionAnswerConfig parseQuestionAnswerConfig(ts::Node node, std::string& source);
    MultipleChoiceConfig parseMultipleChoiceConfig(ts::Node node, std::string& source);
    JsonConfig parseJsonConfig(ts::Node node, std::string& source);
    
    std::string extractStringValue(ts::Node node, std::string& source);
    int extractIntValue(ts::Node node, std::string& source);
    bool extractBoolValue(ts::Node node, std::string& source);
    std::pair<int, int> extractRangeTuple(ts::Node node, std::string& source);
    std::unordered_map<std::string, std::string> extractChoicesMap(ts::Node node, std::string& source);
    
    // find child by field name
    ts::Node findChildByFieldName(ts::Node parent, const std::string& fieldName);
};