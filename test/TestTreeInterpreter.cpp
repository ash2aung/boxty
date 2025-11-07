#include <gtest/gtest.h>
#include "TreeInterpreter.h"
#include <iostream>
#include <string>

class TreeInterpreterTests : public ::testing::Test
{

protected:
    TreeInterpreterTests()
    {
        tree1 = new TreeInterpreter();
        tree2 = new TreeInterpreter();
        tree3 = new TreeInterpreter();
        tree4 = new TreeInterpreter();
    }
    void TearDown() override
    {
        delete tree1;
        delete tree2;
        delete tree3;
        delete tree4;
        tree1 = nullptr;
        tree2 = nullptr;
        tree3 = nullptr;
        tree4 = nullptr;
    }

    TreeInterpreter *tree1;
    TreeInterpreter *tree2;
    TreeInterpreter *tree3;
    TreeInterpreter *tree4;
};

TEST_F(TreeInterpreterTests, retrieveSpecificationPath)
{

    // to minimize the path looked at (tga, October 20)
    std::string newpath = tree2->getGameSpecPath("RockPaperScissors.txt");
    size_t pos = newpath.find("bin/");
    if (pos != std::string::npos)
    {
        newpath = newpath.substr(pos);
    }
    //  std::string newpath =  tree1->getGameSpecPath("RockPaperScissors.txt");

    EXPECT_EQ("bin/resources/specs/RockPaperScissors.txt", newpath);
}
TEST_F(TreeInterpreterTests, parseGameSpecs)
{

    // to minimize the path looked at (tga, October 20)
    std::string newpath = tree2->getGameSpecPath("RockPaperScissors.txt");
    size_t pos = newpath.find("bin/");
    if (pos != std::string::npos)
    {
        newpath = newpath.substr(pos);
    }
    //  std::string newpath =  tree2->getGameSpecPath("RockPaperScissors.txt");

    EXPECT_EQ("bin/resources/specs/RockPaperScissors.txt", newpath);
    ts::Tree tree = tree2->parseGameSpec(newpath);
    ts::Node node = tree.getRootNode();
    ts::Extent<uint32_t> range = node.getByteRange();
    uint32_t end = range.end;
    EXPECT_EQ(end, 1294);
    //the above EXPECT_EQ just checks if the tree was properly parsed based off the root node's byte range
}
TEST_F(TreeInterpreterTests, parsingOfConstants)
{
    std::string newpath = tree3->getGameSpecPath("RockPaperScissors.txt");
    size_t pos = newpath.find("bin/");
    if (pos != std::string::npos)
    {
        newpath = newpath.substr(pos);
    }
    EXPECT_EQ("bin/resources/specs/RockPaperScissors.txt", newpath);
    ts::Tree tree = tree3->parseGameSpec(newpath);
    ts::Node root_node = tree.getRootNode();
    std::string source = tree3->retrieveFileContent(newpath);
    ValueTypeWrapper constants = tree3->parseConstants(root_node);
    std::vector<std::string> validationListName = {"Rock", "Paper", "Scissors"};
    std::vector<std::string> validationListBeats = {"Scissors", "Rock", "Paper"};
    for (int i = 0; i < 3; i++)
    {
        std::string name = (constants["weapons"][i]["name"]);
        EXPECT_EQ(name, validationListName[i]);
        std::string beats = (constants["weapons"][i]["beats"]);
        EXPECT_EQ(beats, validationListBeats[i]);
    }
}

TEST_F(TreeInterpreterTests, RuleExecution){

    /*TODO: Need More Implementation on RuleExecution first*/

    // std::string newpath = tree3->getGameSpecPath("RockPaperScissors.txt");
    // size_t pos = newpath.find("bin/");
    // if (pos != std::string::npos)
    // {
    //     newpath = newpath.substr(pos);
    // }
    // EXPECT_EQ("bin/resources/specs/RockPaperScissors.txt", newpath);
    // ts::Tree tree = tree4->parseGameSpec(newpath);
    // ts::Node root_node = tree.getRootNode();
    // std::string source = tree4->retrieveFileContent(newpath);
    // ValueTypeWrapper constants = tree4->parseConstants(root_node);

    // ts::Node rule_node = root_node.getChild(5).getNamedChild(0).getNamedChild(0).getNamedChild(0).getNamedChild(2).getNamedChild(3);

    // RuleStructure s = tree4->InterpretRules(rule_node, false);
    // ForEach loop = std::get<ForEach>(s);
    // ValueTypeWrapper constants = tree4->parseConstants(root_node);
    // auto& map = boost::variant2::get<std::unordered_map<std::string, boost::recursive_wrapper<ValueTypeWrapper>>>(constants.value);
    // ValueTypeWrapper& wrapper = map["weapons"].get();
    // std::vector<boost::recursive_wrapper<ValueTypeWrapper>> list = boost::variant2::get<std::vector<boost::recursive_wrapper<ValueTypeWrapper>>>(wrapper.value);
    // RuleExecuter re{constants};
    // re(loop);
    
}