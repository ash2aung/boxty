#include <gtest/gtest.h>
#include "TreeInterpreter.h"
#include "RuleVisitor.h"
#include <iostream>
#include <string>
#include <functional>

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

// Tests for Message and Input Rule Parsing

TEST_F(TreeInterpreterTests, ParseMessageRule)
{
    std::string newpath = tree1->getGameSpecPath("RockPaperScissors.txt");
    size_t pos = newpath.find("bin/");
    if (pos != std::string::npos) {
        newpath = newpath.substr(pos);
    }
    
    ts::Tree tree = tree1->parseGameSpec(newpath);
    ts::Node root_node = tree.getRootNode();
    ts::Node rulesNode = root_node.getChildByFieldName("rules");
    
    // Helper lambda to recursively search for message nodes
    std::function<ts::Node(ts::Node)> findMessage = [&](ts::Node node) -> ts::Node {
        if (std::string_view(node.getType()) == "message") {
            return node;
        }
        for (uint32_t i = 0; i < node.getNumNamedChildren(); i++) {
            ts::Node result = findMessage(node.getNamedChild(i));
            if (!result.isNull()) {
                return result;
            }
        }
        return ts::Node(TSNode{}); // Return null node correctly
    };
    
    ts::Node messageNode = findMessage(rulesNode);
    
    if (!messageNode.isNull()) {
        std::vector<ts::Node> children;
        for (uint32_t j = 0; j < messageNode.getNumNamedChildren(); j++) {
            children.push_back(messageNode.getNamedChild(j));
        }
        RuleStructure rs = tree1->handleRuleTypes(messageNode, children);
        
        // Verify it's a MessageRule, not monostate
        EXPECT_TRUE(std::holds_alternative<MessageRule>(rs));
        
        if (std::holds_alternative<MessageRule>(rs)) {
            MessageRule& rule = std::get<MessageRule>(rs);
            // Target should be "all"
            EXPECT_TRUE(std::holds_alternative<std::string>(rule.target));
            if (std::holds_alternative<std::string>(rule.target)) {
                EXPECT_EQ(std::get<std::string>(rule.target), "all");
            }
        }
    } else {
        FAIL() << "No message rule found in the game spec";
    }
}

TEST_F(TreeInterpreterTests, ParseInputChoiceRule)
{
    std::string newpath = tree2->getGameSpecPath("RockPaperScissors.txt");
    size_t pos = newpath.find("bin/");
    if (pos != std::string::npos) {
        newpath = newpath.substr(pos);
    }
    
    ts::Tree tree = tree2->parseGameSpec(newpath);
    ts::Node root_node = tree.getRootNode();
    ts::Node rulesNode = root_node.getChildByFieldName("rules");
    
    // Navigate to find an input_choice rule
    // It's inside: rules -> for_statement -> parallel_for -> input_choice
    bool foundInputChoice = false;
    
    // Helper lambda to recursively search for input_choice nodes
    std::function<ts::Node(ts::Node)> findInputChoice = [&](ts::Node node) -> ts::Node {
        if (node.getType() == std::string_view("input_choice")) {
            return node;
        }
        for (uint32_t i = 0; i < node.getNumNamedChildren(); i++) {
            ts::Node result = findInputChoice(node.getNamedChild(i));
            if (!result.isNull() && result.getType() == std::string_view("input_choice")) {
                return result;
            }
        }
        return ts::Node(TSNode{}); // Return null node correctly
    };
    
    ts::Node inputChoiceNode = findInputChoice(rulesNode);
    
    if (!inputChoiceNode.isNull()) {
        foundInputChoice = true;
        
        std::vector<ts::Node> children;
        for (uint32_t i = 0; i < inputChoiceNode.getNumNamedChildren(); i++) {
            children.push_back(inputChoiceNode.getNamedChild(i));
        }
        RuleStructure rs = tree2->handleRuleTypes(inputChoiceNode, children);
        
        // Verify it's an InputChoiceRule
        EXPECT_TRUE(std::holds_alternative<InputChoiceRule>(rs));
        
        if (std::holds_alternative<InputChoiceRule>(rs)) {
            InputChoiceRule& rule = std::get<InputChoiceRule>(rs);
            // Verify we got a target variable
            EXPECT_FALSE(rule.targetVar.empty());
        }
    }
    
    EXPECT_TRUE(foundInputChoice) << "No input_choice rule found in the game spec";
}
