#include "TreeInterpreter.h"

/*Methods used for my own debugging of the AST/Methods
 related to getting values from AST
-------------------------------------------------------*/
void printByteRange(ts::Node node){
    ts::Extent<uint32_t> thing = node.getByteRange();
    uint32_t start = thing.start;
    uint32_t end = thing.end;
    std::cout<<"start:"<<start<<" | "<<"end:"<<end<<std::endl;
    std::cout<<"-------------------------"<<std::endl;
}


void TreeInterpreter::interactWithTree(ts::Node node, std::string& source){
    ts::Extent<uint32_t> range1 = node.getByteRange();
    printByteRange(node);
    std::cout<<source.size()<<std::endl;
    std::cout<<"-------------------------"<<std::endl;
    std::cout<<source.substr(range1.start, range1.end-range1.start)<<std::endl;
    std::cout<<"-------------------------"<<std::endl;
    std::cout<<node.getNumNamedChildren()<<std::endl;
    std::cout<<"-------------------------"<<std::endl;
    std::cout<<node.getType()<<std::endl;
}



std::string lexicalLeafRetrieval(ts::Node node, std::string& source){
    ts::Extent<uint32_t> thing = node.getByteRange();
    uint32_t start = thing.start;
    uint32_t end = thing.end;
    std::string ret = source.substr(start, end-start);
    return ret;
}

std::string TreeInterpreter::retrieveFileContent(std::string& path){
    std::ifstream ifile{path};
    if (ifile)
    {
        std::string sourcecode{""};
        std::string text{""};
        while (std::getline(ifile, text))
        {
            sourcecode = sourcecode + text;
        }
       return sourcecode;
    }else{
        std::string sourcecode{""};
        ifile.close();
        return sourcecode;
    }
}   



ConstantValueType handleAstTypes(std::string_view parent_x, std::vector<ConstantValueType>& children){
    if(parent_x == "identifier"  || parent_x == "string_text" || parent_x == "quoted_string"){
        ConstantValueType c = std::get<std::string>(children[0]);
        return c;
    }
    else if(parent_x == "map_entry"){
        std::string key = std::get<std::string>(children[0]);
        ConstantValue p;
        p.value[key] = children[1];
        return std::make_shared<ConstantValue>(std::move(p));
    }
    else if(parent_x == "value_map"){
       ConstantValueType main_c = children[0];
       std::shared_ptr<ConstantValue>& main_child = std::get<std::shared_ptr<ConstantValue>>(main_c);

       for(int i = 1; i<children.size(); i++){
            ConstantValueType other_c = children[i];
            std::shared_ptr<ConstantValue> other_child = std::get<std::shared_ptr<ConstantValue>>(other_c);
            main_child->value.merge(other_child->value);
       }
       return main_child;
    }
    else if(parent_x == "expression_list"){
        ConstantValueType list = std::vector<std::shared_ptr<ConstantValue>>();
        auto& l = std::get<std::vector<std::shared_ptr<ConstantValue>>>(list);
        for(int i = 0; i < children.size(); i++){
            std::shared_ptr<ConstantValue> c = std::get<std::shared_ptr<ConstantValue>>(children[i]);
            l.push_back(c);
        }
        return list;
    }
    else{
        return children[0];
    }
    
    //    return main_c;
 

}

ConstantValueType TreeInterpreter::retrieveConstants(ts::Node node, std::string& source){
    if(node.getNumNamedChildren() == 0){
        return lexicalLeafRetrieval(node, source);
    }
    int num_of_children = node.getNumNamedChildren();
    std::vector<ConstantValueType> list;
    for(int i = 0; i < num_of_children; i++){
        ts::Node curr_node = node.getNamedChild(i);
        ConstantValueType type = retrieveConstants(curr_node, source);
        list.push_back(type);
    }
    ConstantValueType parent = handleAstTypes(node.getType(), list);
    return parent;
}
/*
-------------------------------------------------------*/



std::string TreeInterpreter::getGameSpecPath(std::string filename){
    char *path = NULL;
    int length, dirname_length;
    length = wai_getExecutablePath(NULL, 0, &dirname_length);
    if (length > 0)
    {
        path = (char *)malloc(length + 1);
        if (!path)
            abort();

        wai_getExecutablePath(path, length, &dirname_length);
        path[length] = '\0';
        path[dirname_length] = '\0';
        std::string newpath(path);
        free(path);
        newpath.append("/resources/specs/");
        newpath.append(filename);
        return newpath;
    }else{
        return "";
    }
}

TreeInterpreter::TreeInterpreter(){};

ts::Tree TreeInterpreter::parseGameSpec(std::string& path){
    std::ifstream ifile{path};
    ts::Language language = tree_sitter_socialgaming();
    ts::Parser parser{language};
    if (ifile)
    {
        std::string sourcecode{""};
        std::string text{""};
        while (std::getline(ifile, text))
        {
            // sourcecode = sourcecode + text + "\n";
            sourcecode = sourcecode + text;
        }
        ts::Tree tree = parser.parseString(sourcecode);
        ifile.close();
        return tree;
    }else{
        std::string sourcecode{""};
        ts::Tree tree = parser.parseString(sourcecode);
        ifile.close();
        return tree;
    }
}

GameSpecification TreeInterpreter::createSpecification(std::string filename)
{
    std::string newpath = getGameSpecPath(filename);
    ts::Tree tree = parseGameSpec(newpath);
    ts::Node node = tree.getRootNode();
    auto treestring = node.getSExpr();
    std::string sourcecode = "";
    // interactWithTree(node.getNamedChild(1).getNamedChild(0).getNamedChild(0).getNamedChild(1).getNamedChild(0).getNamedChild(0).getNamedChild(0).getNamedChild(0), sourcecode);
    // interactWithTree(node.getNamedChild(1).getNamedChild(0).getNamedChild(0).getNamedChild(1).getNamedChild(0).getNamedChild(0).getNamedChild(0).getNamedChild(0).getNamedChild(0), sourcecode);
    // ConstantValueType c = retrieveConstants(node.getNamedChild(1).getNamedChild(0).getNamedChild(0).getNamedChild(1).getNamedChild(0).getNamedChild(0).getNamedChild(0).getNamedChild(0).getNamedChild(0), sourcecode);
    // ConstantValue& x = *std::get<std::shared_ptr<ConstantValue>>(c);
    // std::string str = std::get<std::string>(x.value["name"]);
    // std::cout<<str<<std::endl;
    GameSpecification specs = GameSpecification();
    setSpecificationProperties(specs, node, sourcecode);
    return specs;
}

void 
TreeInterpreter::setSpecificationProperties(GameSpecification& specs, ts::Node node, std::string& source)
{
    specs.name = "Rock_Paper_Scissors";
    specs.num_rounds = std::pair(0, 5);
    specs.player_range = std::pair(2, 4);
    specs.audience = false;
    specs.public_voting = false;
    setConstants(specs);
    setVariables(specs);
}

void TreeInterpreter::setVariables(GameSpecification &specs)
{
    VariableValue var;
    var.value["winners"] = std::vector<std::string>();
    specs.variables = var;
}

void TreeInterpreter::setConstants(GameSpecification &specs)
{

    ConstantValue weapon_beats;
    weapon_beats.value["beats"] = std::unordered_map<std::string, std::string>();
    auto &beats = std::get<std::unordered_map<std::string, std::string>>(weapon_beats.value["beats"]);
    beats["Rock"] = "Scissors";
    beats["Scissors"] = "Paper";
    beats["Paper"] = "Rock";

    ConstantValue constant;
    constant.value["weapons"] = std::make_shared<ConstantValue>(std::move(weapon_beats));
    specs.constants = std::move(constant);
}
