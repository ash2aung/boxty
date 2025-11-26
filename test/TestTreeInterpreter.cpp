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

/*
A call expression any expression structured
like winners.size() -> where the base expression is winners,
size is the builtIn method name, and the list of arguments inside ().
*/

TEST_F(TreeInterpreterTests, evaluatingCallExpression){
    
    std::string newpath = tree4->getGameSpecPath("RockPaperScissors.txt");
    ts::Tree tree = tree4->parseGameSpec(newpath);
    ts::Node root_node = tree.getRootNode();
    ts::Node rulesNode = root_node.getChildByFieldName("rules");
    ts::Node discardExpr = rulesNode.getNamedChild(0).getNamedChild(0).getNamedChild(0).getNamedChild(2).getNamedChild(0).getNamedChild(0).getNamedChild(0);

    /*First building the expression like in the previous test*/
    Expression expr = tree4->buildExpression(discardExpr);
    ExpressionType exprType = expr.type;
    CallingExpression ce = std::get<CallingExpression>(exprType);
    EXPECT_EQ(ce.method_name, "size");
    
    std::shared_ptr<Expression> base_expr = ce.base_expr;
    Expression baseExpression = *base_expr;
    IdentifierExpression listName = std::get<IdentifierExpression>(baseExpression.type);
    EXPECT_EQ(listName, "winners");

    //Next I'm creating the mock game state, to be replaced by Drishty's GameState
    ValueTypeWrapper constants = tree4->parseConstants(root_node);
    MockGameState gs(constants);

    ValueTypeWrapper v1;
    v1.value = std::string("Bob");
    ValueTypeWrapper v2;
    v2.value = std::string("Jen");
    std::vector<boost::recursive_wrapper<ValueTypeWrapper>> winners;
    winners.reserve(2);
    winners.emplace_back(v1);
    winners.emplace_back(v2);

    ValueTypeWrapper state;
    std::unordered_map<std::string, boost::recursive_wrapper<ValueTypeWrapper>> map;
    state.value = map;
    gs.state = state;
    gs.state["winners"] = winners;

    //Finally the actual evaluation of the expression
    ExpressionEvaluator eval(gs);
    ValueTypeWrapper v3 = evaluateExpression(expr, eval);
    int size = boost::variant2::get<int>(v3.value);
    EXPECT_EQ(2, size);
}


/*
A compound expression is simply any expression similar to the form: "expression1.expression2"
*/
TEST_F(TreeInterpreterTests, buildingCompoundExpression){
    std::string newpath = tree4->getGameSpecPath("RockPaperScissors.txt");
    std::string source = tree4->retrieveFileContent(newpath);
    ts::Tree tree = tree4->parseGameSpec(newpath);
    ts::Node root_node = tree.getRootNode();
    ts::Node rulesNode = root_node.getChildByFieldName("rules");
    ts::Node forRoundExprNode = rulesNode.getNamedChild(0).getNamedChild(0).getNamedChild(0).getNamedChild(1);
    ts::Node compoundExprNode = forRoundExprNode.getNamedChild(0);

    // building the expression "configuration.rounds" first
    Expression expr = tree4->buildExpression(compoundExprNode);
    CompoundExpression compound_expr = std::get<CompoundExpression>(expr.type);
    EXPECT_EQ(compound_expr.exprs[0], "configuration");
    EXPECT_EQ(compound_expr.exprs[1], "rounds");

    //setting up mock_game_state
    ValueTypeWrapper constants = tree4->parseConstants(root_node);
    MockGameState gs(constants);
    ValueTypeWrapper state;
    std::unordered_map<std::string, boost::recursive_wrapper<ValueTypeWrapper>> map;
    state.value = map;
    gs.state = state;
    ValueTypeWrapper v;
    v.value = 4;
    std::unordered_map<std::string, boost::recursive_wrapper<ValueTypeWrapper>> inner_map;
    inner_map["rounds"] = v;
    ValueTypeWrapper inner;
    inner.value = inner_map;
    gs.state["configuration"] = inner;

    //finally evaluating the expression
    ExpressionEvaluator eval(gs);
    ValueTypeWrapper reduced_expr = evaluateExpression(expr, eval);
    int num_of_rounds = static_cast<int>(reduced_expr); /*You can explicitly cast a ValueTypeWrapper into an int.*/
    EXPECT_EQ(num_of_rounds, 4); 
}

TEST_F(TreeInterpreterTests, interactWithTree){
    std::string newpath = tree4->getGameSpecPath("testListOps.game");
    ts::Tree tree = tree4->parseGameSpec(newpath);
    ts::Node root_node = tree.getRootNode();
    ts::Node rulesNode = root_node.getChildByFieldName("rules");
    ts::Node bodyNode = rulesNode.getNamedChild(0);

    // std::cout << "=== Testing Parsing ===\n\n";

    // // Test extend (statement 0)
    // ts::Node extendNode = bodyNode.getNamedChild(0);
    // std::cout << "Statement 0 (extend):\n";
    // tree4->debugRule(extendNode);
    // std::vector<ts::Node> extendChildren = getChildrenNodes(extendNode);
    // RuleStructure extendRule = tree4->handleRuleTypes(extendNode, extendChildren);

    // if (std::holds_alternative<Extend>(extendRule)) {
    //     auto extend = std::get<Extend>(extendRule);
    //     std::cout << "✓ Parsed as Extend\n";
    //     std::cout << "  List name: " << extend.list_name << "\n";
    //     // Can't easily print expression, but structure is there
    // } else {
    //     std::cout << "✗ Failed to parse as Extend\n";
    // }

    // // Test discard (statement 2)
    // ts::Node discardNode = bodyNode.getNamedChild(2);
    // std::cout << "\nStatement 2 (discard):\n";
    // tree4->debugRule(discardNode);
    // std::vector<ts::Node> discardChildren = getChildrenNodes(discardNode);
    // RuleStructure discardRule = tree4->handleRuleTypes(discardNode, discardChildren);

    // if (std::holds_alternative<Discard>(discardRule)) {
    //     auto discard = std::get<Discard>(discardRule);
    //     std::cout << "✓ Parsed as Discard\n";
    //     std::cout << "  List name: " << discard.list_name << "\n";
    // } else {
    //     std::cout << "✗ Failed to parse as Discard\n";
    // }
}

TEST_F(TreeInterpreterTests, ParseExtendRule) {
    std::string path = tree1->getGameSpecPath("testListOps.game");
    ts::Tree parseTree = tree1->parseGameSpec(path);
    ts::Node root = parseTree.getRootNode();
    ts::Node rulesNode = root.getChildByFieldName("rules");
    ts::Node bodyNode = rulesNode.getNamedChild(0);
    
    // Parse first statement (extend)
    ts::Node ruleNode = bodyNode.getNamedChild(0);
    std::vector<ts::Node> children = getChildrenNodes(ruleNode.getNamedChild(0));
    RuleStructure extendRule = tree1->handleRuleTypes(ruleNode.getNamedChild(0), children);
    
    ASSERT_TRUE(std::holds_alternative<Extend>(extendRule));
    
    Extend extend = std::get<Extend>(extendRule);
    EXPECT_EQ(extend.list_name, "winners");
}

TEST_F(TreeInterpreterTests, ParseDiscardRule) {
    std::string path = tree1->getGameSpecPath("testListOps.game");
    ts::Tree parseTree = tree1->parseGameSpec(path);
    ts::Node root = parseTree.getRootNode();
    ts::Node rulesNode = root.getChildByFieldName("rules");
    ts::Node bodyNode = rulesNode.getNamedChild(0);
    
    ts::Node ruleNode = bodyNode.getNamedChild(2);
    std::vector<ts::Node> children = getChildrenNodes(ruleNode.getNamedChild(0));
    RuleStructure discardRule = tree1->handleRuleTypes(ruleNode.getNamedChild(0), children);
    
    ASSERT_TRUE(std::holds_alternative<Discard>(discardRule));
    
    Discard discard = std::get<Discard>(discardRule);
    EXPECT_EQ(discard.list_name, "winners");
}

