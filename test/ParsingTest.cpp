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
    // interp.interactWithTree(root.getNamedChild(1).getNamedChild(0), str);
    // interp.interactWithTree(root.getNamedChild(1).getNamedChild(0).getNamedChild(0), str);
    // interp.interactWithTree(root.getNamedChild(1).getNamedChild(0).getNamedChild(0).getNamedChild(1), str);
    // interp.interactWithTree(root.getNamedChild(1).getNamedChild(0).getNamedChild(0).getNamedChild(1).getNamedChild(0), str);
    interp.interactWithTree(root.getNamedChild(1).getNamedChild(0).getNamedChild(0).getNamedChild(1).getNamedChild(0).getNamedChild(0), str);

    ts::Node expression_node = root.getNamedChild(1).getNamedChild(0).getNamedChild(0).getNamedChild(1).getNamedChild(0).getNamedChild(0).getNamedChild(0);
    interp.interactWithTree(expression_node, str);
    //expression

    ts::Node value_map_node = root.getNamedChild(1).getNamedChild(0).getNamedChild(0).getNamedChild(1).getNamedChild(0).getNamedChild(0).getNamedChild(0).getNamedChild(0);
    interp.interactWithTree(root.getNamedChild(1).getNamedChild(0).getNamedChild(0).getNamedChild(1).getNamedChild(0).getNamedChild(0).getNamedChild(0).getNamedChild(0), str);
    //value_map 
    ts::Node map_entry_node = root.getNamedChild(1).getNamedChild(0).getNamedChild(0).getNamedChild(1).getNamedChild(0).getNamedChild(0).getNamedChild(0).getNamedChild(0).getNamedChild(1);
    interp.interactWithTree(root.getNamedChild(1).getNamedChild(0).getNamedChild(0).getNamedChild(1).getNamedChild(0).getNamedChild(0).getNamedChild(0).getNamedChild(0).getNamedChild(1), str);
    //map_entry


    // ConstantValueType c = interp.retrieveConstants(map_entry_node, str);
    // std::shared_ptr<ConstantValue> cv = std::get<std::shared_ptr<ConstantValue>>(c);
    // ConstantValueType r = cv->value["beats"];
    // std::string s = std::get<std::string>(r);
    // std::cout<<"beats: "<< s << std::endl;

    //value_map
    // ConstantValueType c = interp.retrieveConstants(value_map_node, str);
    // std::shared_ptr<ConstantValue> cv = std::get<std::shared_ptr<ConstantValue>>(c);

    // ConstantValueType beats = cv->value["beats"];
    // std::string s = std::get<std::string>(beats);
    // std::cout<<"beats: "<< s << std::endl;

    // ConstantValueType name = cv->value["name"];
    // std::string s2 = std::get<std::string>(name);
    // std::cout<<"name: "<< s2 << std::endl;

    //expression(-> value_map)
    // ConstantValueType c = interp.retrieveConstants(expression_node, str);
    // std::shared_ptr<ConstantValue> cv = std::get<std::shared_ptr<ConstantValue>>(c);

    // ConstantValueType beats = cv->value["beats"];
    // std::string s = std::get<std::string>(beats);
    // std::cout<<"beats: "<< s << std::endl;

    // ConstantValueType name = cv->value["name"];
    // std::string s2 = std::get<std::string>(name);
    // std::cout<<"name: "<< s2 << std::endl;

    
    
}
