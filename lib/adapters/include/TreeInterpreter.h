#include <cstdlib>
#include <cpp-tree-sitter.h>
#include <string>
#include <cassert>
#include <cstdio>
#include <memory>
#include <fstream>
#include <iostream>
#include <ostream>
#include <string>
#include <vector>
#include <unordered_map>
#include <map>
#include "whereami.h"
// #include "GameSpecification.h"
#include "Rule.h"


extern "C" {
const TSLanguage* tree_sitter_socialgaming();
}

class TreeInterpreter{
    public:
        void interactWithTree(ts::Node node);
        TreeInterpreter();
        ts::Tree createSpecification(std::string filename);
        ValueTypeWrapper retrieveConstants(ts::Node node);
        ts::Tree parseGameSpec(std::string& path);
        void setSpecificationProperties(ts::Node node);
        std::string getGameSpecPath(std::string filename);
        std::string retrieveFileContent(std::string& path);
        void setVariables(GameSpecification& specs);
        void setConstants(GameSpecification& specs);

        static std::vector<std::string_view> nodesToTypes(std::vector<ts::Node>& list);
        Rule* createRules(ts::Node parent, std::vector<ts::Node> &children);
        void InterpretRules(ts::Node node);
    private:
        //abstract syntax tree
        GameSpecification game_spec;
        std::string source_code;
        ts::Tree* ast;
        ts::Node* astRoot;
};
