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
#include "GameSpecification.h"


extern "C" {
const TSLanguage* tree_sitter_socialgaming();
}

class TreeInterpreter{
    public:
        void interactWithTree(ts::Node node, std::string& source);
        TreeInterpreter();
        GameSpecification createSpecification(std::string filename);
        ConstantValueType retrieveConstants(ts::Node node, std::string& source);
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
};
