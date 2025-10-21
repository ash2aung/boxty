#include "TreeInterpreter.h"
#include <iostream>
#include <string>


int main(){
    TreeInterpreter interp;
    std::string filename = "RockPaperScissors.txt";
    std::string path = interp.getGameSpecPath(filename);

    ts::Tree tree = interp.parseGameSpec(path);
    ts::Node root = tree.getRootNode();


    std::string str = interp.retrieveFileContent(path);

    ts::Node list_expr_node = root.getNamedChild(1).getNamedChild(0).getNamedChild(0).getNamedChild(1).getNamedChild(0).getNamedChild(0);

    interp.interactWithTree(root.getNamedChild(1), str);
    // ValueTypeWrapper constants = interp.retrieveConstants(root.getNamedChild(1), str);
    // ValueTypeWrapper vv = constants["constants"];
    // std::string s = constants["weapons"][0]["name"];
    // for(int i = 0; i<3; i++){
    //     std::string name = constants["weapons"][i]["name"];
    //     std::string beats = constants["weapons"][i]["beats"];
    //     std::cout<<name<<" beats "<< beats <<std::endl;
    // }
    // std::string josh = constants["josh"];
    // std::cout<<josh<<std::endl;

   

}
