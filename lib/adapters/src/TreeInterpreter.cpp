#include "TreeInterpreter.h"
#include <boost/variant2/variant.hpp>
#include <ranges>
#include <algorithm>
#include <cstdio>
#include <iterator>
#include <bits/stdc++.h>
/*Methods used for my own debugging of the AST/Methods
 related to getting values from AST
-------------------------------------------------------*/
void printByteRange(ts::Node node)
{
    ts::Extent<uint32_t> thing = node.getByteRange();
    uint32_t start = thing.start;
    uint32_t end = thing.end;
    std::cout << "start:" << start << " | " << "end:" << end << std::endl;
    std::cout << "-------------------------" << std::endl;
}

void TreeInterpreter::interactWithTree(ts::Node node)
{
    ts::Extent<uint32_t> range1 = node.getByteRange();
    printByteRange(node);
    std::cout << source_code.size() << std::endl;
    std::cout << "-------------------------" << std::endl;
    std::cout << source_code.substr(range1.start, range1.end - range1.start) << std::endl;
    std::cout << "-------------------------" << std::endl;
    std::cout << node.getNumNamedChildren() << std::endl;
    std::cout << "-------------------------" << std::endl;
    std::cout << node.getType() << std::endl;
}
/*
-------------------------------------------------------*/
std::string TreeInterpreter::retrieveFileContent(std::string &path)
{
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
    }
    else
    {
        std::string sourcecode{""};
        ifile.close();
        return sourcecode;
    }
}

ValueTypeWrapper &ValueTypeWrapper::operator[](int index)
{
    if (auto values = boost::variant2::get_if<std::vector<boost::recursive_wrapper<ValueTypeWrapper>>>(&value))
    {
        return (*values).at(index).get();
    }
    else
    {
        std::cout << "failed to get value from unordered map" << '\n';
        throw std::bad_variant_access();
    }
}

ValueTypeWrapper &ValueTypeWrapper::operator[](std::string key)
{
    if (auto values = boost::variant2::get_if<std::unordered_map<std::string, boost::recursive_wrapper<ValueTypeWrapper>>>(&value))
        return (*values)[key].get();
    else
    {
        std::cout << "failed to get value from unordered map" << '\n';
        throw std::bad_variant_access();
    }
}
ValueTypeWrapper::operator std::string()
{
    if (const std::string *val = boost::variant2::get_if<std::string>(&value))
    {
        return *val;
    }
    else
    {
        std::cout << "implicit conversion to std::string failed" << '\n';
        throw std::bad_variant_access{};
    }
}
ValueTypeWrapper::operator std::vector<boost::recursive_wrapper<ValueTypeWrapper>>(){
     if (const std::vector<boost::recursive_wrapper<ValueTypeWrapper>> *val = boost::variant2::get_if<std::vector<boost::recursive_wrapper<ValueTypeWrapper>>>(&value))
    {
        return *val;
    }
    else
    {
        std::cout << "implicit conversion to vector failed" << '\n';
        throw std::bad_variant_access{};
    }
}

ValueTypeWrapper &ValueTypeWrapper::operator=(ValueType other_value)
{
    value = other_value;
    return *this;
}

ValueTypeWrapper::ValueTypeWrapper(ValueType value_type)
{
    value = value_type;
}

std::string lexicalLeafRetrieval(ts::Node node, std::string &source)
{
    ts::Extent<uint32_t> thing = node.getByteRange();
    uint32_t start = thing.start;
    uint32_t end = thing.end;
    std::string ret = source.substr(start, end - start);
    return ret;
}

ValueTypeWrapper handleAstTypes(std::string_view parent_x, std::vector<ValueTypeWrapper> &children)
{
    if (parent_x == "identifier" || parent_x == "string_text" || parent_x == "quoted_string")
    {
        ValueType v = boost::variant2::get<std::string>(children[0].value);
        ValueTypeWrapper vtr = v;
        return vtr;
    }
    else if (parent_x == "map_entry")
    {
        std::string key = boost::variant2::get<std::string>(children[0].value);
        ValueType vt = std::unordered_map<std::string, boost::recursive_wrapper<ValueTypeWrapper>>();
        ValueTypeWrapper vtr = vt;

        ValueType v = children[1].value;
        ValueTypeWrapper val = v;

        vtr[key] = val;
        return vtr;
    }
    else if (parent_x == "value_map")
    {
        ValueType main_child = children[0].value;
        auto &map = boost::variant2::get<std::unordered_map<std::string, boost::recursive_wrapper<ValueTypeWrapper>>>(main_child);

        for (int i = 1; i < children.size(); i++)
        {
            ValueType other_child = children[i].value;
            auto &other_child_map = boost::variant2::get<std::unordered_map<std::string, boost::recursive_wrapper<ValueTypeWrapper>>>(other_child);
            map.merge(other_child_map);
        }
        ValueTypeWrapper vtr = main_child;
        return vtr;
    }
    else if (parent_x == "expression_list")
    {
        std::vector<boost::recursive_wrapper<ValueTypeWrapper>> list = std::vector<boost::recursive_wrapper<ValueTypeWrapper>>();
        for (int i = 0; i < children.size(); i++)
        {
            boost::recursive_wrapper<ValueTypeWrapper> child = children[i];
            list.push_back(child);
        }
        ValueType vt = list;
        ValueTypeWrapper vtr = vt;
        return vtr;
    }
    else
    {
        return children[0];
    }
}

ValueTypeWrapper TreeInterpreter::retrieveConstants(ts::Node node)
{
    if (node.getNumNamedChildren() == 0)
    {
        std::string s = lexicalLeafRetrieval(node, source_code);
        ValueType vt = s;
        ValueTypeWrapper vtr = vt;
        return vtr;
    }
    int num_of_children = node.getNumNamedChildren();
    std::vector<ValueTypeWrapper> list;
    for (int i = 0; i < num_of_children; i++)
    {
        ts::Node curr_node = node.getNamedChild(i);
        ValueTypeWrapper type = retrieveConstants(curr_node);
        list.push_back(type);
    }
    ValueTypeWrapper parent = handleAstTypes(node.getType(), list);
    return parent;
}


std::string TreeInterpreter::getGameSpecPath(std::string filename)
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

        // Added this due to file location mismatch on others computers
        // tga, October 20th
        size_t pos = newpath.find("bin/");
        if (pos != std::string::npos)
        {
            newpath = newpath.substr(pos);
        }
        // end of edit

        newpath.append("/resources/specs/");
        newpath.append(filename);
        return newpath;
    }
    else
    {
        return "";
    }
}

TreeInterpreter::TreeInterpreter() {};

ts::Tree TreeInterpreter::parseGameSpec(std::string &path)
{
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
        source_code = sourcecode;
        ifile.close();
        return tree;
    }
    else
    {
        std::string sourcecode{""};
        ts::Tree tree = parser.parseString(sourcecode);
        ifile.close();
        return tree;
    }
}

ts::Tree TreeInterpreter::createSpecification(std::string filename)
{
    std::string newpath = getGameSpecPath(filename);
    ts::Tree tree = parseGameSpec(newpath);
    ts::Node node = tree.getRootNode();
    auto treestring = node.getSExpr();
    setSpecificationProperties(node);
    return tree;
}

void TreeInterpreter::setSpecificationProperties(ts::Node node)
{
    game_spec.name = "Rock_Paper_Scissors";
    game_spec.num_rounds = std::pair(0, 5);
    game_spec.player_range = std::pair(2, 4);
    game_spec.audience = false;
    game_spec.public_voting = false;
    game_spec.constants = retrieveConstants(node.getNamedChild(1));
}

std::vector<std::string_view> TreeInterpreter::nodesToTypes(std::vector<ts::Node> &list)
{
    auto corresponding_types = list | std::views::transform([](ts::Node node)
                                                            { return node.getType(); });
    auto return_list = corresponding_types | std::ranges::to<std::vector<std::string_view>>();
    return return_list;
}

Rule* TreeInterpreter::createRules(ts::Node parent, std::vector<ts::Node> &children)
{
    std::vector<std::string_view> corresponding_types = TreeInterpreter::nodesToTypes(children);

    std::vector<std::string_view> loop = {"identifier", "expression", "body"};
    std::string_view parent_type = parent.getType();

    bool is_loop = equal(loop.begin(), loop.end(), corresponding_types.begin());
    std::string key = lexicalLeafRetrieval(children[1], source_code);
    const std::vector<boost::recursive_wrapper<ValueTypeWrapper>>& list = game_spec.constants[key];

    if (parent_type == "for" && is_loop)
    {
        Rule* forEachLoop = new Rule();
        forEachLoop->action  = [&list](boost::recursive_wrapper<ValueTypeWrapper> vtr, Rule* rule)->Rule*
        {   
            for(auto item : list){
                if(rule != nullptr)
                    rule->action(item, nullptr);
            }
        };
        return forEachLoop;
    }
    return nullptr;
}

void TreeInterpreter::InterpretRules(ts::Node node)
{
    //TODO -> NOT IMPLEMENTED YET
    // if (node.getNumNamedChildren() == 0)
    // {

    //     // std::string s = lexicalLeafRetrieval(node, source);
    // }
    // int num_of_children = node.getNumNamedChildren();
    // std::vector<ts::Node> list;
    // for (int i = 0; i < num_of_children; i++)
    // {
    //     ts::Node curr_node = node.getNamedChild(i);
    //     list.push_back(curr_node);
    // }
    // ValueTypeWrapper parent = handleAstTypes(node.getType(), list);
    // return parent;
}





