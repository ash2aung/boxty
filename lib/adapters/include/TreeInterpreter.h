#include <cstdlib>
#include <cpp-tree-sitter.h>
#include <string>
#include <cassert>
#include <cstdio>
#include <memory>
#include <fstream>
#include <iostream>
#include <ostream>
#include <map>
#include "whereami.h"
#include "GameSpecification.h"


extern "C" {
const TSLanguage* tree_sitter_socialgaming();
}

class TreeInterpreter{
    public:
        void interactWithTree(ts::Node node, std::string& source);
        TreeInterpreter(std::string filename);
        GameSpecification createSpecification();
        void setVariables(GameSpecification& specs);
        void setConstants(GameSpecification& specs);
    private:
        //abstract syntax tree
        ts::Tree* ast;
        ts::Node* astRoot;
};
