#include "TreeInterpreter.h"
#include <boost/variant2/variant.hpp>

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

ValueTypeWrapper& ValueTypeWrapper::operator[](int index){
    if (auto values = boost::variant2::get_if<std::vector<boost::recursive_wrapper<ValueTypeWrapper>>>(&value)){
            return (*values).at(index).get();
    }else{
        std::cout << "failed to get value from unordered map" << '\n';
        throw std::bad_variant_access();
    }
}

ValueTypeWrapper& ValueTypeWrapper::operator[](std::string key){
    if (auto values = boost::variant2::get_if<std::unordered_map<std::string, boost::recursive_wrapper<ValueTypeWrapper>>>(&value))
              return (*values)[key].get();
        else{
            std::cout << "failed to get value from unordered map" << '\n';
            throw std::bad_variant_access();
        }
}
ValueTypeWrapper::operator std::string(){
    if (const std::string* val = boost::variant2::get_if<std::string>(&value)){
        return *val;
    }else{
        throw std::bad_variant_access{};
    }
}

ValueTypeWrapper& ValueTypeWrapper::operator=(ValueType other_value) {
    value = other_value;   
    return *this;                
}

ValueTypeWrapper::ValueTypeWrapper(ValueType value_type){
    value = value_type;
}


std::string lexicalLeafRetrieval(ts::Node node, std::string& source){
    ts::Extent<uint32_t> thing = node.getByteRange();
    uint32_t start = thing.start;
    uint32_t end = thing.end;
    std::string ret = source.substr(start, end-start);
    return ret;
}

ValueTypeWrapper handleAstTypes(std::string_view parent_x, std::vector<ValueTypeWrapper>& children){
    if(parent_x == "identifier"  || parent_x == "string_text" || parent_x == "quoted_string"){
        ValueType v = boost::variant2::get<std::string>(children[0].value);
        ValueTypeWrapper vtr = v;
        return vtr;
    }
    else if(parent_x == "map_entry"){
        std::string key = boost::variant2::get<std::string>(children[0].value);
        ValueType vt = std::unordered_map<std::string, boost::recursive_wrapper<ValueTypeWrapper>>();
        ValueTypeWrapper vtr = vt;

        ValueType v = children[1].value;
        ValueTypeWrapper val = v;

        vtr[key] = val;
        return vtr;
    }
    else if(parent_x == "value_map"){
       ValueType main_child = children[0].value;
       auto& map = boost::variant2::get<std::unordered_map<std::string, boost::recursive_wrapper<ValueTypeWrapper>>>(main_child);

       for(int i = 1; i<children.size(); i++){
            ValueType other_child = children[i].value;
            auto& other_child_map = boost::variant2::get<std::unordered_map<std::string, boost::recursive_wrapper<ValueTypeWrapper>>>(other_child);
            map.merge(other_child_map);
       }
       ValueTypeWrapper vtr = main_child;
       return vtr;
    }
    else if(parent_x == "expression_list"){
        std::vector<boost::recursive_wrapper<ValueTypeWrapper>> list = std::vector<boost::recursive_wrapper<ValueTypeWrapper>>();
        for(int i = 0; i < children.size(); i++){
            boost::recursive_wrapper<ValueTypeWrapper> child = children[i];
            list.push_back(child);
        }
        ValueType vt = list;
        ValueTypeWrapper vtr = vt;
        return vtr;
    }
    else{
        return children[0];
    }

}

ValueTypeWrapper TreeInterpreter::retrieveConstants(ts::Node node, std::string& source){
    if(node.getNumNamedChildren() == 0){
        std::string s = lexicalLeafRetrieval(node, source);
        ValueType vt = s;
        ValueTypeWrapper vtr = vt;
        return vtr;
    }
    int num_of_children = node.getNumNamedChildren();
    std::vector<ValueTypeWrapper> list;
    for(int i = 0; i < num_of_children; i++){
        ts::Node curr_node = node.getNamedChild(i);
        ValueTypeWrapper type = retrieveConstants(curr_node, source);
        list.push_back(type);
    }
    ValueTypeWrapper parent = handleAstTypes(node.getType(), list);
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

        // Added this due to file location mismatch on others computers
        // tga, October 20th
        size_t pos = newpath.find("bin/");
        if (pos != std::string::npos) {
            newpath = newpath.substr(pos);
        }
        // end of edit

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
    specs.constants = retrieveConstants(node.getNamedChild(1), source);
}

