#include <gtest/gtest.h>
#include "TreeInterpreter.h"
#include "GameState.h"
#include "RuleVisitor.h"
#include <iostream>
#include <string>
#include <functional>

class ListRulesTest : public ::testing::Test
{
protected:
    void SetUp() override
    {
        interpreter = new TreeInterpreter();
    }

    void TearDown() override
    {
        delete interpreter;
        interpreter = nullptr;
    }

    TreeInterpreter* interpreter;
};

// Extend //
TEST_F(ListRulesTest, ParseExtendRule) {
    std::string path = interpreter->getGameSpecPath("testListOps.game");
    ts::Tree parseTree = interpreter->parseGameSpec(path);
    ts::Node root = parseTree.getRootNode();
    ts::Node rulesNode = root.getChildByFieldName("rules");
    ts::Node bodyNode = rulesNode.getNamedChild(0);
    
    // Parse first statement (extend)
    ts::Node ruleNode = bodyNode.getNamedChild(0);
    std::vector<ts::Node> children = getChildrenNodes(ruleNode.getNamedChild(0));
    RuleStructure extendRule = interpreter->handleRuleTypes(ruleNode.getNamedChild(0), children);
    
    ASSERT_TRUE(std::holds_alternative<Extend>(extendRule));
    
    Extend extend = std::get<Extend>(extendRule);
    EXPECT_EQ(extend.list_name, "winners");

    // Verify the expression is an identifier
    ASSERT_TRUE(std::holds_alternative<IdentifierExpression>(extend.expression.type));
    IdentifierExpression expr = std::get<IdentifierExpression>(extend.expression.type);
    EXPECT_EQ(expr, "weapons");
}

// TEST_F(ListRulesTest, ExtendWithSimpleList)
// {
//     std::string path = interpreter->getGameSpecPath("testListOps.game");
//     ts::Tree parseTree = interpreter->parseGameSpec(path);
//     GameSpecification spec = interpreter->createSpecification("testListOps.game");
//     auto gs = std::make_shared<GameState>(std::make_shared<const GameSpecification>(spec));
//     // Debugging
//     auto type = (*gs)["winners"].value.index();
//     std::cout << "Winners index = " << type << std::endl;
    
//     // winners is empty, weapons has items
//     ValueTypeWrapper& winners = (*gs)["winners"];
//     ValueList& winnersList = winners;
//     EXPECT_EQ(winnersList.size(), 0);
    
//     // Parse the extend rule
//     ts::Node root = parseTree.getRootNode();
//     ts::Node rulesNode = root.getChildByFieldName("rules");
//     ts::Node bodyNode = rulesNode.getNamedChild(0);
//     ts::Node ruleNode = bodyNode.getNamedChild(0);
    
//     std::vector<ts::Node> children = getChildrenNodes(ruleNode.getNamedChild(0));
//     RuleStructure extendRule = interpreter->handleRuleTypes(ruleNode.getNamedChild(0), children);
    
//     // Execute the extend rule
//     RuleExecuter executer(gs);
//     execute_statement(extendRule, executer);
    
//     // Verify winners now contains the weapons
//     ValueList& updatedWinners = winners;
//     EXPECT_EQ(updatedWinners.size(), 3);
// }

// TEST_F(ListRulesTest, ExtendWithNonEmptyList)
// {
//     std::string path = interpreter->getGameSpecPath("testListOps.game");
//     ts::Tree parseTree = interpreter->parseGameSpec(path);
//     GameSpecification spec = interpreter->createSpecification("testListOps.game");
//     auto gs = std::make_shared<GameState>(std::make_shared<const GameSpecification>(spec));
    
//     // Pre-populate winners with one item
//     ValueTypeWrapper& winners = (*gs)["winners"];
//     ValueList& winnersList = winners;
    
//     ValueMap initialItem;
//     initialItem["name"] = ValueTypeWrapper("ExistingWinner");
//     ValueTypeWrapper itemWrapper(initialItem);
//     winnersList.push_back(itemWrapper);
    
//     EXPECT_EQ(winnersList.size(), 1);
    
//     // Parse and execute extend rule
//     ts::Node root = parseTree.getRootNode();
//     ts::Node rulesNode = root.getChildByFieldName("rules");
//     ts::Node bodyNode = rulesNode.getNamedChild(0);
//     ts::Node ruleNode = bodyNode.getNamedChild(0);
    
//     std::vector<ts::Node> children = getChildrenNodes(ruleNode.getNamedChild(0));
//     RuleStructure extendRule = interpreter->handleRuleTypes(ruleNode.getNamedChild(0), children);
    
//     RuleExecuter executer(gs);
//     execute_statement(extendRule, executer);
    
//     // Verify list was extended (1 original + 3 weapons = 4)
//     ValueList& updatedWinners = winners;
//     EXPECT_EQ(updatedWinners.size(), 4);
    
//     // Verify original item is still there
//     ValueTypeWrapper& firstItem = updatedWinners[0].get();
//     EXPECT_EQ(std::string(firstItem["name"]), "ExistingWinner");
// }

// TEST_F(ListRulesTest, ExtendWithCompoundExpression)
// {
//     std::string path = interpreter->getGameSpecPath("testListOps.game");
//     ts::Tree parseTree = interpreter->parseGameSpec(path);
//     ts::Node root = parseTree.getRootNode();
//     ts::Node rulesNode = root.getChildByFieldName("rules");
//     ts::Node bodyNode = rulesNode.getNamedChild(0);
    
//     // Extend players with weapons.elements.name;
//     ts::Node ruleNode = bodyNode.getNamedChild(1);
//     std::vector<ts::Node> children = getChildrenNodes(ruleNode.getNamedChild(0));
//     RuleStructure extendRule = interpreter->handleRuleTypes(ruleNode.getNamedChild(0), children);
    
//     ASSERT_TRUE(std::holds_alternative<Extend>(extendRule));
    
//     Extend extend = std::get<Extend>(extendRule);
//     EXPECT_EQ(extend.list_name, "players");
    
//     // Verify the expression is a compound expression
//     ASSERT_TRUE(std::holds_alternative<CompoundExpression>(extend.expression.type));
// }

TEST_F(ListRulesTest, ExtendThrowsOnInvalidListName)
{
    GameSpecification spec = interpreter->createSpecification("testListOps.game");
    auto gs = std::make_shared<GameState>(std::make_shared<const GameSpecification>(spec));
    
    // Create an extend rule with a non-existent list
    Expression expr;
    expr.type = IdentifierExpression("weapons");
    Extend badExtend("nonExistentList", expr);
    
    RuleExecuter executer(gs);
    
    // Should throw runtime_error
    EXPECT_THROW(executer(badExtend), std::runtime_error);
}

TEST_F(ListRulesTest, ExtendThrowsOnNonListTarget)
{
    GameSpecification spec = interpreter->createSpecification("testListOps.game");
    auto gs = std::make_shared<GameState>(std::make_shared<const GameSpecification>(spec));
    
    // Add a non-list variable
    ValueTypeWrapper notAList(42);
    gs->setValue("notAList", notAList);
    
    Expression expr;
    expr.type = IdentifierExpression("weapons");
    Extend badExtend("notAList", expr);
    
    RuleExecuter executer(gs);
    
    EXPECT_THROW(executer(badExtend), std::runtime_error);
}

// Discard //
TEST_F(ListRulesTest, ParseDiscardRule) {
    std::string path = interpreter->getGameSpecPath("testListOps.game");
    ts::Tree parseTree = interpreter->parseGameSpec(path);
    ts::Node root = parseTree.getRootNode();
    ts::Node rulesNode = root.getChildByFieldName("rules");
    ts::Node bodyNode = rulesNode.getNamedChild(0);
    
    ts::Node ruleNode = bodyNode.getNamedChild(2);
    std::vector<ts::Node> children = getChildrenNodes(ruleNode.getNamedChild(0));
    RuleStructure discardRule = interpreter->handleRuleTypes(ruleNode.getNamedChild(0), children);
    
    ASSERT_TRUE(std::holds_alternative<Discard>(discardRule));
    
    Discard discard = std::get<Discard>(discardRule);
    EXPECT_EQ(discard.list_name, "winners");

    // Verify the expression is a number
    ASSERT_TRUE(std::holds_alternative<Number>(discard.expression.type));
    Number count = std::get<Number>(discard.expression.type);
    EXPECT_EQ(count, 2);
}

TEST_F(ListRulesTest, DiscardWithLiteralNumber)
{
    std::string path = interpreter->getGameSpecPath("testListOps.game");
    ts::Tree parseTree = interpreter->parseGameSpec(path);
    GameSpecification spec = interpreter->createSpecification("testListOps.game");
    auto gs = std::make_shared<GameState>(std::make_shared<const GameSpecification>(spec));
    
    // Populate winners list
    ValueTypeWrapper& winners = (*gs)["winners"];
    //ValueList& winnersList = winners;
    
    // for (int i = 0; i < 5; i++) {
    //     ValueMap item;
    //     item["id"] = ValueTypeWrapper(i);
    //     ValueTypeWrapper itemWrapper(item);
    //     winnersList.push_back(itemWrapper);
    // }
    
    // EXPECT_EQ(winnersList.size(), 5);
    
    // // Parse the discard rule: discard 2 from winners;
    // ts::Node root = parseTree.getRootNode();
    // ts::Node rulesNode = root.getChildByFieldName("rules");
    // ts::Node bodyNode = rulesNode.getNamedChild(0);
    // ts::Node ruleNode = bodyNode.getNamedChild(2);
    
    // std::vector<ts::Node> children = getChildrenNodes(ruleNode.getNamedChild(0));
    // RuleStructure discardRule = interpreter->handleRuleTypes(ruleNode.getNamedChild(0), children);
    
    // RuleExecuter executer(gs);
    // execute_statement(discardRule, executer);
    
    // // Should have 3 items left (5 - 2)
    // ValueList& updatedWinners = winners;
    // EXPECT_EQ(updatedWinners.size(), 3);
    
    // // Verify first two items were removed (items 0 and 1)
    // // Remaining should be items 2, 3, 4
    // EXPECT_EQ(int(updatedWinners[0].get()["id"]), 2);
    // EXPECT_EQ(int(updatedWinners[1].get()["id"]), 3);
    // EXPECT_EQ(int(updatedWinners[2].get()["id"]), 4);
}

// TEST_F(ListRulesTest, DiscardWithExpression)
// {
//     std::string path = interpreter->getGameSpecPath("testListOps.game");
//     ts::Tree parseTree = interpreter->parseGameSpec(path);
//     GameSpecification spec = interpreter->createSpecification("testListOps.game");
//     auto gs = std::make_shared<GameState>(std::make_shared<const GameSpecification>(spec));
    
//     // Populate winners and players lists
//     ValueTypeWrapper& winners = (*gs)["winners"];
//     ValueList& winnersList = winners;
    
//     ValueTypeWrapper& players = (*gs)["players"];
//     ValueList& playersList = players;
    
//     // Add 5 winners
//     for (int i = 0; i < 5; i++) {
//         winnersList.push_back(ValueTypeWrapper(i));
//     }
    
//     // Add 2 players
//     for (int i = 0; i < 2; i++) {
//         playersList.push_back(ValueTypeWrapper(i));
//     }
    
//     EXPECT_EQ(winnersList.size(), 5);
//     EXPECT_EQ(playersList.size(), 2);
    
//     // Parse the discard rule
//     ts::Node root = parseTree.getRootNode();
//     ts::Node rulesNode = root.getChildByFieldName("rules");
//     ts::Node bodyNode = rulesNode.getNamedChild(0);
    
//     // Discard winners.size() from players;
//     ts::Node ruleNode = bodyNode.getNamedChild(3);
//     std::vector<ts::Node> children = getChildrenNodes(ruleNode.getNamedChild(0));
//     RuleStructure discardRule = interpreter->handleRuleTypes(ruleNode.getNamedChild(0), children);
    
//     RuleExecuter executer(gs);
//     execute_statement(discardRule, executer);
    
//     // Should discard 5 items, but only 2 exist, so list should be empty
//     ValueList& updatedPlayers = players;
//     EXPECT_EQ(updatedPlayers.size(), 0);
// }

// TEST_F(ListRulesTest, DiscardMoreThanExists)
// {
//     GameSpecification spec = interpreter->createSpecification("testListOps.game");
//     auto gs = std::make_shared<GameState>(std::make_shared<const GameSpecification>(spec));
    
//     ValueTypeWrapper& winners = (*gs)["winners"];
//     ValueList& winnersList = winners;
    
//     // Add only 2 items
//     winnersList.push_back(ValueTypeWrapper("Item1"));
//     winnersList.push_back(ValueTypeWrapper("Item2"));
    
//     EXPECT_EQ(winnersList.size(), 2);
    
//     // Try to discard 5 items
//     Expression expr;
//     expr.type = Number(5);
//     Discard discardRule("winners", expr);
    
//     RuleExecuter executer(gs);
    
//     // Should not throw, just remove all items
//     EXPECT_NO_THROW(executer(discardRule));
    
//     ValueList& updatedWinners = winners;
//     EXPECT_EQ(updatedWinners.size(), 0);
// }

// TEST_F(ListRulesTest, DiscardZero)
// {
//     GameSpecification spec = interpreter->createSpecification("testListOps.game");
//     auto gs = std::make_shared<GameState>(std::make_shared<const GameSpecification>(spec));
    
//     ValueTypeWrapper& winners = (*gs)["winners"];
//     ValueList& winnersList = winners;
    
//     winnersList.push_back(ValueTypeWrapper("Item1"));
//     winnersList.push_back(ValueTypeWrapper("Item2"));
    
//     EXPECT_EQ(winnersList.size(), 2);
    
//     // Discard 0 items
//     Expression expr;
//     expr.type = Number(0);
//     Discard discardRule("winners", expr);
    
//     RuleExecuter executer(gs);
//     executer(discardRule);
    
//     // List should remain unchanged
//     ValueList& updatedWinners = winners;
//     EXPECT_EQ(updatedWinners.size(), 2);
// }

// TEST_F(ListRulesTest, DiscardThrowsOnNegativeCount)
// {
//     GameSpecification spec = interpreter->createSpecification("testListOps.game");
//     auto gs = std::make_shared<GameState>(std::make_shared<const GameSpecification>(spec));
    
//     ValueTypeWrapper& winners = (*gs)["winners"];
//     ValueList& winnersList = winners;
//     winnersList.push_back(ValueTypeWrapper("Item1"));
    
//     // Try to discard negative number
//     Expression expr;
//     expr.type = Number(-5);
//     Discard discardRule("winners", expr);
    
//     RuleExecuter executer(gs);
    
//     EXPECT_THROW(executer(discardRule), std::invalid_argument);
// }

// TEST_F(ListRulesTest, DiscardThrowsOnInvalidListName)
// {
//     GameSpecification spec = interpreter->createSpecification("testListOps.game");
//     auto gs = std::make_shared<GameState>(std::make_shared<const GameSpecification>(spec));
    
//     Expression expr;
//     expr.type = Number(2);
//     Discard badDiscard("nonExistentList", expr);
    
//     RuleExecuter executer(gs);
    
//     EXPECT_THROW(executer(badDiscard), std::runtime_error);
// }

// TEST_F(ListRulesTest, DiscardThrowsOnNonListTarget)
// {
//     GameSpecification spec = interpreter->createSpecification("testListOps.game");
//     auto gs = std::make_shared<GameState>(std::make_shared<const GameSpecification>(spec));
    
//     // Add a non-list variable
//     ValueTypeWrapper notAList(42);
//     gs->setValue("notAList", notAList);
    
//     Expression expr;
//     expr.type = Number(2);
//     Discard badDiscard("notAList", expr);
    
//     RuleExecuter executer(gs);
    
//     EXPECT_THROW(executer(badDiscard), std::runtime_error);
// }

// TEST_F(ListRulesTest, DiscardThrowsOnNonIntExpression)
// {
//     GameSpecification spec = interpreter->createSpecification("testListOps.game");
//     auto gs = std::make_shared<GameState>(std::make_shared<const GameSpecification>(spec));
    
//     ValueTypeWrapper& winners = (*gs)["winners"];
//     ValueList& winnersList = winners;
//     winnersList.push_back(ValueTypeWrapper("Item1"));
    
//     // Create an expression that evaluates to a string
//     ValueTypeWrapper stringVal("not a number");
//     gs->setValue("stringVar", stringVal);
    
//     Expression expr;
//     expr.type = IdentifierExpression("stringVar");
//     Discard badDiscard("winners", expr);
    
//     RuleExecuter executer(gs);
    
//     EXPECT_THROW(executer(badDiscard), std::runtime_error);
// }