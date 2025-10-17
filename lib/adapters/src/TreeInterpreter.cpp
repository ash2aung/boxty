#include "TreeInterpreter.h"

void printByteRange(ts::Node node){
    ts::Extent<uint32_t> thing = node.getByteRange();
    uint32_t start = thing.start;
    uint32_t end = thing.end;
    std::cout<<"start:"<<start<<" | "<<"end:"<<end<<std::endl;
    std::cout<<"-------------------------"<<std::endl;
}

void TreeInterpreter::interactWithTree(ts::Node node, std::string& source){
    ts::Extent<uint32_t> range1 = node.getByteRange();
    ts::Extent<uint32_t> range2 = node.getByteRange();
    printByteRange(node);
    std::cout<<source.size()<<std::endl;
    std::cout<<"-------------------------"<<std::endl;
    std::cout<<source.substr(range1.start, range1.end-range1.start)<<std::endl;
    std::cout<<"-------------------------"<<std::endl;
    std::cout<<node.getNumNamedChildren()<<std::endl;
    std::cout<<"-------------------------"<<std::endl;
    std::cout<<node.getType()<<std::endl;
}


ts::Node retrieveConstants(ts::Node node, std::string& source){
    if(node.getNumNamedChildren() == 0){
        return node;
    }
}

TreeInterpreter::TreeInterpreter(std::string filename)
{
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
        std::cout << "dirname: " << newpath << std::endl;
        std::ifstream ifile{newpath};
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
            ts::Node node = tree.getRootNode();
            auto treestring = node.getSExpr();
            // interactWithTree(node.getNamedChild(1).getNamedChild(0).getNamedChild(0).getNamedChild(1).getNamedChild(0).getNamedChild(0).getNamedChild(0).getNamedChild(0), sourcecode);
            interactWithTree(node.getNamedChild(1).getNamedChild(0).getNamedChild(0).getNamedChild(1).getNamedChild(0).getNamedChild(0).getNamedChild(0).getNamedChild(0).getNamedChild(0).getNamedChild(1).getNamedChild(0).getNamedChild(0), sourcecode);

        }
        else
        {
            std::cout << "Doesn't exist" << std::endl;
        }
        ifile.close();
    }
}

GameSpecification TreeInterpreter::createSpecification()
{
    auto specs = GameSpecification();
    specs.name = "Rock_Paper_Scissors";
    specs.num_rounds = std::pair(0, 5);
    specs.player_range = std::pair(2, 4);
    specs.audience = false;
    specs.public_voting = false;
    setConstants(specs);
    setVariables(specs);
    return specs;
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
