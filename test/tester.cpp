#include "TreeInterpreter.h"

#include <iostream>
#include <string>

int main(){
    TreeInterpreter interp;
    std::string path = interp.getGameSpecPath("RockPaperScissors.txt");
    ts::Tree tree = interp.parseGameSpec(path);
    ts::Node root = tree.getRootNode();
    std::string source = interp.retrieveFileContent(path);
    // interp.interactWithTree(root.getNamedChild(5).getNamedChild(0).getNamedChild(0), source);
    // interp.interactWithTree(root.getNamedChild(5).getNamedChild(0).getNamedChild(0).getNamedChild(0).getNamedChild(0), source);

    //type:rule
    ts::Node weapon_loop = root.getNamedChild(5).getNamedChild(0).getNamedChild(0).getNamedChild(0).getNamedChild(2).getNamedChild(3);

    interp.interactWithTree(weapon_loop.getNamedChild(0), source);

}