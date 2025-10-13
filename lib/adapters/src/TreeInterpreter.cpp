#include "TreeInterpreter.h"

TreeInterpreter::TreeInterpreter(std::string filename)
{

    std::ifstream ifile{filename};

    ts::Language language = tree_sitter_socialgaming();
    ts::Parser parser{language};

    if (ifile)
    {
        std::string sourcecode{""};
        std::string text{""};
        while (std::getline(ifile, text))
        {
            std::cout << sourcecode << std::endl;
            sourcecode = sourcecode + text + "\n";
        }
        ts::Tree tree = parser.parseString(sourcecode);
        ts::Node node = tree.getRootNode();

        // astRoot = &node;
        // ast = &tree;
        auto treestring = node.getSExpr();
        printf("Syntax tree: %s\n", treestring.get());
    }
    else
    {
        std::cout << "Doesn't exist" << std::endl;
    }
    ifile.close();
  
}

GameSpecification TreeInterpreter::createSpecification(){
    auto specs = GameSpecification();  
    specs.name = "Rock_Paper_Scissors";
    specs.num_rounds = std::pair(0, 5);
    specs.player_range = std::pair(2,4);
    specs.audience = false;
    specs.public_voting = false;
    setConstants(specs);
    setVariables(specs);
    return specs;
}

void TreeInterpreter::setVariables(GameSpecification& specs){
    VariableValue var;
    var.value["winners"] = std::vector<std::string>();
    specs.variables = var;
}

void TreeInterpreter::setConstants(GameSpecification& specs){
    
    ConstantValue weapon_beats;
    weapon_beats.value["beats"] = std::unordered_map<std::string, std::string>();
    auto& beats = std::get<std::unordered_map<std::string, std::string>>(weapon_beats.value["beats"]);
    beats["Rock"] = "Scissors";
    beats["Scissors"] = "Paper";
    beats["Paper"] = "Rock";

    ConstantValue constant;
    constant.value["weapons"] = std::make_shared<ConstantValue>(std::move(weapon_beats));
    specs.constants = std::move(constant);
}

