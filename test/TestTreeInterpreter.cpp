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

TEST_F(TreeInterpreterTests, parseVariables)
{
    std::string newpath = tree3->getGameSpecPath("RockPaperScissors.txt");
    size_t pos = newpath.find("bin/");
    if (pos != std::string::npos) {
        newpath = newpath.substr(pos);
    }
    EXPECT_EQ("bin/resources/specs/RockPaperScissors.txt", newpath);
    ts::Tree tree = tree3->parseGameSpec(newpath);
    ts::Node root = tree.getRootNode();
    ValueTypeWrapper variables = tree3->parseVariables(root);
    // debug 
    std::cout << "VARIABLE KEYS:\n";
    for (auto &pair : boost::variant2::get<std::unordered_map<std::string, boost::recursive_wrapper<ValueTypeWrapper>>>(variables.value)) {
        std::cout << "[" << pair.first << "]\n";
    }
    //  Check that "winners" exists
    ASSERT_NO_THROW(variables["winners"]);
    // Check it's a list
    ValueTypeWrapper winnersWrapper = variables["winners"];
    ASSERT_TRUE(boost::variant2::holds_alternative<
        std::vector<boost::recursive_wrapper<ValueTypeWrapper>>>(winnersWrapper.value));

    auto &list = boost::variant2::get<std::vector<boost::recursive_wrapper<ValueTypeWrapper>>>(winnersWrapper.value);
    EXPECT_EQ(list.size(), 0);
}

TEST_F(TreeInterpreterTests, parsePerPlayer)
{
    std::string newpath = tree3->getGameSpecPath("RockPaperScissors.txt");
    size_t pos = newpath.find("bin/");
    if (pos != std::string::npos){
        newpath = newpath.substr(pos);
    }
    EXPECT_EQ("bin/resources/specs/RockPaperScissors.txt", newpath);
    ts::Tree tree = tree3->parseGameSpec(newpath);
    ts::Node root = tree.getRootNode();
    ValueTypeWrapper perPlayer = tree3->parsePerPlayer(root);
    ValueTypeWrapper winsWrapper = perPlayer["wins"];
    ASSERT_TRUE(boost::variant2::holds_alternative<int>(winsWrapper.value));
    int wins = boost::variant2::get<int>(winsWrapper.value);
    EXPECT_EQ(wins, 0);
}

TEST_F(TreeInterpreterTests, parsePerAudience)
{
    std::string newpath = tree3->getGameSpecPath("RockPaperScissors.txt");
    size_t pos = newpath.find("bin/");
    if (pos != std::string::npos){
        newpath = newpath.substr(pos);
    }
    EXPECT_EQ("bin/resources/specs/RockPaperScissors.txt", newpath);
    ts::Tree tree = tree3->parseGameSpec(newpath);
    ts::Node root = tree.getRootNode();
    ValueTypeWrapper perAudience = tree3->parsePerAudience(root);
    EXPECT_TRUE(perAudience.isEmptyMap());
}

/*
A call expression any expression structured
like winners.size() -> where the base expression is winners,
size is the builtIn method name, and the list of arguments inside ().
*/

// TEST_F(TreeInterpreterTests, buildingCallExpression){
//     std::string newpath = tree4->getGameSpecPath("RockPaperScissors.txt");
//     ts::Tree tree = tree4->parseGameSpec(newpath);
//     ts::Node root_node = tree.getRootNode();
//     ts::Node rulesNode = root_node.getChildByFieldName("rules");
//     ts::Node discardExpr = rulesNode.getNamedChild(0).getNamedChild(0).getNamedChild(0).getNamedChild(2).getNamedChild(0).getNamedChild(0).getNamedChild(0);

//     Expression expr = tree4->buildExpression(discardExpr);
//     ExpressionType exprType = expr.type;
//     EXPECT_EQ(exprType.index(), 1);
//     CallingExpression ce = std::get<CallingExpression>(exprType);
//     EXPECT_EQ(ce.method_name, "size");
    
//     std::shared_ptr<Expression> base_expr = ce.base_expr;
//     Expression baseExpression = *base_expr;
//     IdentifierExpression listName = std::get<IdentifierExpression>(baseExpression.type);
//     EXPECT_EQ(listName, "winners");
// }

TEST_F(TreeInterpreterTests, evaluatingCallExpression){
    std::string newpath = tree4->getGameSpecPath("RockPaperScissors.txt");
    ts::Tree tree = tree4->parseGameSpec(newpath);
    ts::Node root_node = tree.getRootNode();
    ts::Node rulesNode = root_node.getChildByFieldName("rules");
    ts::Node discardExpr = rulesNode.getNamedChild(0).getNamedChild(0).getNamedChild(0).getNamedChild(2).getNamedChild(0).getNamedChild(0).getNamedChild(0);

    Expression expr = tree4->buildExpression(discardExpr);
    ExpressionType exprType = expr.type;
    EXPECT_EQ(exprType.index(), 1);
    CallingExpression ce = std::get<CallingExpression>(exprType);
    EXPECT_EQ(ce.method_name, "size");
    
    std::shared_ptr<Expression> base_expr = ce.base_expr;
    Expression baseExpression = *base_expr;
    IdentifierExpression listName = std::get<IdentifierExpression>(baseExpression.type);
    EXPECT_EQ(listName, "winners");

    ValueTypeWrapper constants = tree4->parseConstants(root_node);
    MockGameState gs(constants);

    ValueTypeWrapper v1;
    v1.value = std::string("dog");
    ValueTypeWrapper v2;
    v2.value = std::string("cat");

    std::vector<boost::recursive_wrapper<ValueTypeWrapper>> winners;
    winners.reserve(2);
    winners.emplace_back(v1);
    winners.emplace_back(v2);

    // ValueTypeWrapper state;
    // std::unordered_map<std::string, boost::recursive_wrapper<ValueTypeWrapper>> map;
    // state.value = map;
    // gs.state = state;
    // gs.state["winners"] = winners;
    // ExpressionEvaluator eval(gs);
    // ValueTypeWrapper v = evaluateExpression(expr, eval);

}

