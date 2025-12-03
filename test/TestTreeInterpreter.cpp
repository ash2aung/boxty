#include <gtest/gtest.h>
#include "TreeInterpreter.h"
#include "ListOps.h"
#include "GameState.h"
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

// TEST_F(TreeInterpreterTests, retrieveSpecificationPath)
// {

//     // to minimize the path looked at (tga, October 20)
//     std::string newpath = tree2->getGameSpecPath("RockPaperScissors.txt");
//     size_t pos = newpath.find("bin/");
//     if (pos != std::string::npos)
//     {
//         newpath = newpath.substr(pos);
//     }
//     //  std::string newpath =  tree1->getGameSpecPath("RockPaperScissors.txt");

//     EXPECT_EQ("bin/resources/specs/RockPaperScissors.txt", newpath);
// }
// TEST_F(TreeInterpreterTests, parseGameSpecs)
// {

//     // to minimize the path looked at (tga, October 20)
//     std::string newpath = tree2->getGameSpecPath("RockPaperScissors.txt");
//     size_t pos = newpath.find("bin/");
//     if (pos != std::string::npos)
//     {
//         newpath = newpath.substr(pos);
//     }
//     //  std::string newpath =  tree2->getGameSpecPath("RockPaperScissors.txt");

//     EXPECT_EQ("bin/resources/specs/RockPaperScissors.txt", newpath);
//     ts::Tree tree = tree2->parseGameSpec(newpath);
//     ts::Node node = tree.getRootNode();
//     ts::Extent<uint32_t> range = node.getByteRange();
//     uint32_t end = range.end;
//     EXPECT_EQ(end, 1294);
//     //the above EXPECT_EQ just checks if the tree was properly parsed based off the root node's byte range
// }

// TEST_F(TreeInterpreterTests, parsingOfConstants)
// {
//     std::string newpath = tree3->getGameSpecPath("RockPaperScissors.txt");
//     size_t pos = newpath.find("bin/");
//     if (pos != std::string::npos)
//     {
//         newpath = newpath.substr(pos);
//     }
//     EXPECT_EQ("bin/resources/specs/RockPaperScissors.txt", newpath);
//     ts::Tree tree = tree3->parseGameSpec(newpath);
//     ts::Node root_node = tree.getRootNode();
//     std::string source = tree3->retrieveFileContent(newpath);
//     ValueTypeWrapper constants = tree3->parseConstants(root_node);
//     std::vector<std::string> validationListName = {"Rock", "Paper", "Scissors"};
//     std::vector<std::string> validationListBeats = {"Scissors", "Rock", "Paper"};
//     for (int i = 0; i < 3; i++)
//     {
//         std::string name = (constants["weapons"][i]["name"]);
//         EXPECT_EQ(name, validationListName[i]);
//         std::string beats = (constants["weapons"][i]["beats"]);
//         EXPECT_EQ(beats, validationListBeats[i]);
//     }
// }

// TEST_F(TreeInterpreterTests, parseVariables)
// {
//     std::string newpath = tree3->getGameSpecPath("RockPaperScissors.txt");
//     size_t pos = newpath.find("bin/");
//     if (pos != std::string::npos) {
//         newpath = newpath.substr(pos);
//     }
//     EXPECT_EQ("bin/resources/specs/RockPaperScissors.txt", newpath);
//     ts::Tree tree = tree3->parseGameSpec(newpath);
//     ts::Node root = tree.getRootNode();
//     ValueTypeWrapper variables = tree3->parseVariables(root);
//     // debug 
//     std::cout << "VARIABLE KEYS:\n";
//     for (auto &pair : boost::variant2::get<std::unordered_map<std::string, boost::recursive_wrapper<ValueTypeWrapper>>>(variables.value)) {
//         std::cout << "[" << pair.first << "]\n";
//     }
//     //  Check that "winners" exists
//     ASSERT_NO_THROW(variables["winners"]);
//     // Check it's a list
//     ValueTypeWrapper winnersWrapper = variables["winners"];
//     ASSERT_TRUE(boost::variant2::holds_alternative<
//         std::vector<boost::recursive_wrapper<ValueTypeWrapper>>>(winnersWrapper.value));

//     auto &list = boost::variant2::get<std::vector<boost::recursive_wrapper<ValueTypeWrapper>>>(winnersWrapper.value);
//     EXPECT_EQ(list.size(), 0);
// }

// TEST_F(TreeInterpreterTests, parsePerPlayer)
// {
//     std::string newpath = tree3->getGameSpecPath("RockPaperScissors.txt");
//     size_t pos = newpath.find("bin/");
//     if (pos != std::string::npos){
//         newpath = newpath.substr(pos);
//     }
//     EXPECT_EQ("bin/resources/specs/RockPaperScissors.txt", newpath);
//     ts::Tree tree = tree3->parseGameSpec(newpath);
//     ts::Node root = tree.getRootNode();
//     ValueTypeWrapper perPlayer = tree3->parsePerPlayer(root);
//     ValueTypeWrapper winsWrapper = perPlayer["wins"];
//     ASSERT_TRUE(boost::variant2::holds_alternative<int>(winsWrapper.value));
//     int wins = boost::variant2::get<int>(winsWrapper.value);
//     EXPECT_EQ(wins, 0);
// }

// TEST_F(TreeInterpreterTests, parsePerAudience)
// {
//     std::string newpath = tree3->getGameSpecPath("RockPaperScissors.txt");
//     size_t pos = newpath.find("bin/");
//     if (pos != std::string::npos){
//         newpath = newpath.substr(pos);
//     }
//     EXPECT_EQ("bin/resources/specs/RockPaperScissors.txt", newpath);
//     ts::Tree tree = tree3->parseGameSpec(newpath);
//     ts::Node root = tree.getRootNode();
//     ValueTypeWrapper perAudience = tree3->parsePerAudience(root);
//     EXPECT_TRUE(perAudience.isEmptyMap());
// }

// /*
// A call expression any expression structured
// like winners.size() -> where the base expression is winners,
// size is the builtIn method name, and the list of arguments inside ().
// */

// TEST_F(TreeInterpreterTests, evaluatingCallExpression){
//     std::string newpath = tree4->getGameSpecPath("RockPaperScissors.txt");
//     ts::Tree tree = tree4->parseGameSpec(newpath);

//     GameSpecification spec = tree4->createSpecification("RockPaperScissors.txt");
//     GameState gs{std::make_shared<const GameSpecification>(spec)};

//     ts::Node root_node = tree.getRootNode();
//     ts::Node rulesNode = root_node.getChildByFieldName("rules");
//     ts::Node discardExpr = rulesNode.getNamedChild(0).getNamedChild(0).getNamedChild(0).getNamedChild(2).getNamedChild(0).getNamedChild(0).getNamedChild(0);

//     /*First building the expression like in the previous test*/
//     Expression expr = tree4->buildExpression(discardExpr);
//     ExpressionType exprType = expr.type;
//     CallingExpression ce = std::get<CallingExpression>(exprType);
//     EXPECT_EQ(ce.method_name, "size");
    
//     std::shared_ptr<Expression> base_expr = ce.base_expr;
//     Expression baseExpression = *base_expr;
//     IdentifierExpression listName = std::get<IdentifierExpression>(baseExpression.type);
//     EXPECT_EQ(listName, "winners");

//     ValueTypeWrapper v1;
//     v1.value = std::string("Bob");
//     ValueTypeWrapper v2;
//     v2.value = std::string("Jen");
//     // std::vector<boost::recursive_wrapper<ValueTypeWrapper>> winners;
//     // winners.reserve(2);

//     ValueTypeWrapper& wrapped = gs["winners"];
//     ValueList& winners = wrapped;
//     winners.emplace_back(v1);
//     winners.emplace_back(v2);
//     ExpressionEvaluator eval{gs};
//     ValueTypeWrapper v3 = evaluateExpression(expr, eval);
//     int size = static_cast<int>(v3);
//     EXPECT_EQ(2, size);
// }


// /*
// A compound expression is simply any expression similar to the form: "expression1.expression2"
// */
// TEST_F(TreeInterpreterTests, buildingCompoundExpression){
//     std::string newpath = tree4->getGameSpecPath("RockPaperScissors.txt");
//     std::string source = tree4->retrieveFileContent(newpath);

//     ts::Tree tree = tree4->parseGameSpec(newpath);

//     GameSpecification spec = tree4->createSpecification("RockPaperScissors.txt");
//     GameState gs{std::make_shared<const GameSpecification>(spec)};

//     ts::Node root_node = tree.getRootNode();
//     ts::Node rulesNode = root_node.getChildByFieldName("rules");
//     ts::Node forRoundExprNode = rulesNode.getNamedChild(0).getNamedChild(0).getNamedChild(0).getNamedChild(1);
//     ts::Node compoundExprNode = forRoundExprNode.getNamedChild(0);

//     // building the expression "configuration.rounds" first
//     Expression expr = tree4->buildExpression(compoundExprNode);
//     CompoundExpression compound_expr = std::get<CompoundExpression>(expr.type);
//     EXPECT_EQ(compound_expr.exprs[0], "configuration");
//     EXPECT_EQ(compound_expr.exprs[1], "rounds");


    
//     ValueTypeWrapper v;
//     v.value = 4;
//     std::unordered_map<std::string, boost::recursive_wrapper<ValueTypeWrapper>> inner_map;
//     inner_map["rounds"] = v;
//     ValueTypeWrapper inner;
//     inner.value = inner_map;
//     gs.setValue("configuration", inner);


//     //finally evaluating the expression
//     ExpressionEvaluator eval(gs);
//     ValueTypeWrapper reduced_expr = evaluateExpression(expr, eval);
//     int num_of_rounds = static_cast<int>(reduced_expr); /*You can explicitly cast a ValueTypeWrapper into an int.*/
//     EXPECT_EQ(num_of_rounds, 4); 
// }

// TEST_F(TreeInterpreterTests, evaluatingCallExpressionWithArgs){
//     std::string newpath = tree4->getGameSpecPath("RockPaperScissors.txt");
//     std::string source = tree4->retrieveFileContent(newpath);

//     ts::Tree tree = tree4->parseGameSpec(newpath);

//     GameSpecification spec = tree4->createSpecification("RockPaperScissors.txt");
//     GameState gs{std::make_shared<const GameSpecification>(spec)};

//     ts::Node root_node = tree.getRootNode();
//     ts::Node rulesNode = root_node.getChildByFieldName("rules");
//     ts::Node forRoundExprNode = rulesNode.getNamedChild(0).getNamedChild(0).getNamedChild(0).getNamedChild(1);

//     Expression expression = tree4->buildExpression(forRoundExprNode);
//     CallingExpression ce = std::get<CallingExpression>(expression.type);
//     BuiltIn methodName = ce.method_name;
//     EXPECT_EQ(methodName, "upfrom");
//     ArgumentList argList = ce.list;
//     EXPECT_EQ(argList.empty, false);
//     std::shared_ptr<Expression> arg_expression = argList.base_expr[0];
//     Number num = std::get<Number>(arg_expression->type);
//     EXPECT_EQ(num, 1);



//     ValueTypeWrapper v;
//     v.value = 4;
//     std::unordered_map<std::string, boost::recursive_wrapper<ValueTypeWrapper>> inner_map;
//     inner_map["rounds"] = v;
//     ValueTypeWrapper inner;
//     inner.value = inner_map;
//     gs.setValue("configuration", inner);
    
//     ExpressionEvaluator eval(gs);
//     ValueTypeWrapper reduced_expr = evaluateExpression(expression, eval);
//     ValueList list = reduced_expr;

//     std::vector<int> expected_output = {1,2,3,4};
//     for(size_t i = 0; i < list.size(); i++){
//         int number = static_cast<int>(list[i].get());
//         EXPECT_EQ(number, expected_output[i]);
//     }
// }

// //Specifically checking if winners.size() = players.size()
// TEST_F(TreeInterpreterTests, evaluatingEqualsExpression){
//     std::string newpath = tree4->getGameSpecPath("RockPaperScissors.txt");
//     std::string source = tree4->retrieveFileContent(newpath);
//     ts::Tree tree = tree4->parseGameSpec(newpath);
//     GameSpecification spec = tree4->createSpecification("RockPaperScissors.txt");
//     GameState gs{std::make_shared<const GameSpecification>(spec)};

//     ts::Node root_node = tree.getRootNode();
//     ts::Node rulesNode = root_node.getChildByFieldName("rules");
//     ts::Node expr_node = rulesNode.getNamedChild(0).getNamedChild(0).getNamedChild(0).getNamedChild(2).getNamedChild(4).getNamedChild(0).getNamedChild(1).getNamedChild(0);
//     ts::Node equal_expr = expr_node.getNamedChild(0);
//     Expression expression = tree4->buildExpression(equal_expr);

//     BooleanExpression equality_expr = std::get<BooleanExpression>(expression.type);
//     std::string _operator = equality_expr._operator;
//     std::shared_ptr<Expression> lefthand = equality_expr.lefthand;
//     std::shared_ptr<Expression> righthand = equality_expr.righthand;

//     CallingExpression left = std::get<CallingExpression>(lefthand->type);
//     CallingExpression right = std::get<CallingExpression>(righthand->type);
//     EXPECT_EQ(_operator, "=");

//     ValueList players;
//     ValueTypeWrapper player;
//     player.value = std::string("Bob");
//     players.emplace_back(player);
//     ValueTypeWrapper wrapper;
//     wrapper.value = players;
//     gs.setValue("players", wrapper);
    
//     ExpressionEvaluator eval(gs);
//     ValueTypeWrapper reduced_expr = evaluateExpression(expression, eval);
//     bool sameSize = static_cast<bool>(reduced_expr);
//     EXPECT_EQ(sameSize, false); //since players.size() == 1 and winners.size() == 0
// }




// //Specifically checking if players.elements.weapon.contains(weapon.name) is true
// TEST_F(TreeInterpreterTests, callingExpressionContains){
//     std::string newpath = tree4->getGameSpecPath("RockPaperScissors.txt");
//     std::string source = tree4->retrieveFileContent(newpath);
//     ts::Tree tree = tree4->parseGameSpec(newpath);
//     GameSpecification spec = tree4->createSpecification("RockPaperScissors.txt");
//     GameState gs{std::make_shared<const GameSpecification>(spec)};

//     ts::Node root_node = tree.getRootNode();
//     ts::Node rulesNode = root_node.getChildByFieldName("rules");
//     ts::Node expr_node = rulesNode.getNamedChild(0).getNamedChild(0).getNamedChild(0).getNamedChild(2).getNamedChild(3).getNamedChild(0);
//     ts::Node contains_expr_node = expr_node.getNamedChild(2).getNamedChild(0).getNamedChild(0).getNamedChild(0).getNamedChild(0);
//     tree4->interactWithTree(contains_expr_node);

//     Expression expression = tree4->buildExpression(contains_expr_node);
//     ExpressionType exprType = expression.type;
//     CallingExpression ce = std::get<CallingExpression>(exprType);
//     EXPECT_EQ(ce.method_name, "contains");
//     ArgumentList argList = ce.list;
//     EXPECT_EQ(argList.empty, false);
//     std::shared_ptr<Expression> arg_expression = argList.base_expr[0];
//     CompoundExpression compound_expr = std::get<CompoundExpression>(arg_expression->type);

//     ValueList weapon;
//     ValueTypeWrapper weapon1;
//     weapon1.value = std::string("Rock");
//     ValueTypeWrapper weapon2;
//     weapon2.value = std::string("Paper");
//     weapon.emplace_back(weapon1);
//     weapon.emplace_back(weapon2);
    
//     std::unordered_map<std::string, boost::recursive_wrapper<ValueTypeWrapper>> inner_map;
//     ValueTypeWrapper weaponWrapped;
//     weaponWrapped.value = weapon;

//     inner_map["weapon"] = weaponWrapped;
//     ValueTypeWrapper inner;
//     inner.value = inner_map;

//     std::unordered_map<std::string, boost::recursive_wrapper<ValueTypeWrapper>> holdElements;
//     holdElements["elements"] = inner;
//     ValueTypeWrapper outer;
//     outer.value = holdElements;
//     gs.setValue("players", outer);

//     std::unordered_map<std::string, boost::recursive_wrapper<ValueTypeWrapper>> names;
//     ValueTypeWrapper name;
//     name.value = std::string("Rock");
//     names["name"] = name;
//     ValueTypeWrapper wrapper;
//     wrapper.value = names;
//     gs.setValue("weapon", wrapper);

//     ExpressionEvaluator eval(gs);
//     ValueTypeWrapper reduced_expr = evaluateExpression(expression, eval);
//     bool contains = static_cast<bool>(reduced_expr);
//     EXPECT_EQ(contains, true);
// }

// //Specifically checking if !players.elements.weapon.contains(weapon.name) is false
// TEST_F(TreeInterpreterTests, negatedExpression){
//     std::string newpath = tree4->getGameSpecPath("RockPaperScissors.txt");
//     std::string source = tree4->retrieveFileContent(newpath);
//     ts::Tree tree = tree4->parseGameSpec(newpath);
//     GameSpecification spec = tree4->createSpecification("RockPaperScissors.txt");
//     GameState gs{std::make_shared<const GameSpecification>(spec)};

//     ts::Node root_node = tree.getRootNode();
//     ts::Node rulesNode = root_node.getChildByFieldName("rules");
//     ts::Node expr_node = rulesNode.getNamedChild(0).getNamedChild(0).getNamedChild(0).getNamedChild(2).getNamedChild(3).getNamedChild(0);
//     ts::Node negated_expr = expr_node.getNamedChild(2).getNamedChild(0).getNamedChild(0).getNamedChild(0);
//     tree4->interactWithTree(negated_expr);

//     Expression expression = tree4->buildExpression(negated_expr);
//     ExpressionType exprType = expression.type;
//     NegatedExpression negated = std::get<NegatedExpression>(exprType);
//     ValueList weapon;
//     ValueTypeWrapper weapon1;
//     weapon1.value = std::string("Rock");
//     ValueTypeWrapper weapon2;
//     weapon2.value = std::string("Paper");
//     weapon.emplace_back(weapon1);
//     weapon.emplace_back(weapon2);
    
//     std::unordered_map<std::string, boost::recursive_wrapper<ValueTypeWrapper>> inner_map;
//     ValueTypeWrapper weaponWrapped;
//     weaponWrapped.value = weapon;

//     inner_map["weapon"] = weaponWrapped;
//     ValueTypeWrapper inner;
//     inner.value = inner_map;

//     std::unordered_map<std::string, boost::recursive_wrapper<ValueTypeWrapper>> holdElements;
//     holdElements["elements"] = inner;
//     ValueTypeWrapper outer;
//     outer.value = holdElements;
//     gs.setValue("players", outer);

//     std::unordered_map<std::string, boost::recursive_wrapper<ValueTypeWrapper>> names;
//     ValueTypeWrapper name;
//     name.value = std::string("Rock");
//     names["name"] = name;
//     ValueTypeWrapper wrapper;
//     wrapper.value = names;
//     gs.setValue("weapon", wrapper);

//     ExpressionEvaluator eval(gs);
//     ValueTypeWrapper reduced_expr = evaluateExpression(expression, eval);
//     bool contains = static_cast<bool>(reduced_expr);
//     EXPECT_EQ(contains, false);
// }

// //specificaly checking -> winners.size() = players.size() || winners.size() = 0
// TEST_F(TreeInterpreterTests, evaluatingORExpression){
//     std::string newpath = tree4->getGameSpecPath("RockPaperScissors.txt");
//     std::string source = tree4->retrieveFileContent(newpath);
//     ts::Tree tree = tree4->parseGameSpec(newpath);
//     GameSpecification spec = tree4->createSpecification("RockPaperScissors.txt");
//     GameState gs{std::make_shared<const GameSpecification>(spec)};

//     ts::Node root_node = tree.getRootNode();
//     ts::Node rulesNode = root_node.getChildByFieldName("rules");
//     ts::Node expr_node = rulesNode.getNamedChild(0).getNamedChild(0).getNamedChild(0).getNamedChild(2).getNamedChild(4).getNamedChild(0).getNamedChild(1).getNamedChild(0);
//     ts::Node or_expr = expr_node;
//     tree4->interactWithTree(or_expr);
//     Expression expression = tree4->buildExpression(or_expr);
//     BooleanExpression or_expression = std::get<BooleanExpression>(expression.type);
//     std::string _operator = or_expression._operator;
//     EXPECT_EQ(_operator, "||");

//     ValueList players;
//     ValueTypeWrapper player;
//     player.value = std::string("Bob");
//     players.emplace_back(player);
//     ValueTypeWrapper wrapper;
//     wrapper.value = players;
//     gs.setValue("players", wrapper);
    
//     ExpressionEvaluator eval(gs);
//     ValueTypeWrapper reduced_expr = evaluateExpression(expression, eval);
//     bool result = static_cast<bool>(reduced_expr);
//     EXPECT_EQ(result, true); //true since the winners array should be of size 0
// }

// //
// TEST_F(TreeInterpreterTests, evaluatingCollectBuiltIn){
//     std::string newpath = tree4->getGameSpecPath("RockPaperScissors.txt");
//     std::string source = tree4->retrieveFileContent(newpath);
//     ts::Tree tree = tree4->parseGameSpec(newpath);
//     GameSpecification spec = tree4->createSpecification("RockPaperScissors.txt");
//     GameState gs{std::make_shared<const GameSpecification>(spec)};

//     ts::Node root_node = tree.getRootNode();
//     ts::Node rulesNode = root_node.getChildByFieldName("rules");
//     ts::Node collect_expr = rulesNode.getNamedChild(0).getNamedChild(0).getNamedChild(0).getNamedChild(2).getNamedChild(3).getNamedChild(0).getNamedChild(2).getNamedChild(0).getNamedChild(0).getNamedChild(1).getNamedChild(1).getNamedChild(0).getNamedChild(0).getNamedChild(1);
//     Expression expression = tree4->buildExpression(collect_expr);
//     ExpressionType exprType = expression.type;
//     CallingExpression ce = std::get<CallingExpression>(exprType);

//     std::string weapon = "Rock";
//     ValueTypeWrapper weapon_wrapper;
//     weapon_wrapper.value = weapon;
//     ValueMap player;
//     player["weapon"] = weapon_wrapper;
//     ValueTypeWrapper player_wrapper;
//     player_wrapper.value = player;

//     ValueList elements;
//     elements.emplace_back(player_wrapper);
//     ValueTypeWrapper wrap_elements;
//     wrap_elements.value = elements;

//     ValueMap holdElements;
//     holdElements["elements"] = wrap_elements;
    
//     ValueTypeWrapper outer;
//     outer.value = holdElements;
//     gs.setValue("players", outer);

//     ValueMap beats;
//     beats["beats"] = ValueTypeWrapper("Rock");
//     ValueTypeWrapper beats_wrapper;
//     beats_wrapper.value = beats;
//     gs.setValue("weapon", beats_wrapper);
//     ExpressionEvaluator eval(gs);
//     ValueTypeWrapper reduced_expr = evaluateExpression(expression, eval);
//     ValueList winners = reduced_expr;
//     EXPECT_EQ(winners.size(), 1);
//     EXPECT_EQ(std::string(reduced_expr[0]["weapon"]), "Rock");
// }


// // Tests for Message and Input Rule Parsing

// TEST_F(TreeInterpreterTests, ParseMessageRule)
// {
//     std::string newpath = tree1->getGameSpecPath("RockPaperScissors.txt");
//     size_t pos = newpath.find("bin/");
//     if (pos != std::string::npos) {
//         newpath = newpath.substr(pos);
//     }
    
//     ts::Tree tree = tree1->parseGameSpec(newpath);
//     ts::Node root_node = tree.getRootNode();
//     ts::Node rulesNode = root_node.getChildByFieldName("rules");
    
//     // Helper lambda to recursively search for message nodes
//     std::function<ts::Node(ts::Node)> findMessage = [&](ts::Node node) -> ts::Node {
//         if (std::string_view(node.getType()) == "message") {
//             return node;
//         }
//         for (uint32_t i = 0; i < node.getNumNamedChildren(); i++) {
//             ts::Node result = findMessage(node.getNamedChild(i));
//             if (!result.isNull()) {
//                 return result;
//             }
//         }
//         return ts::Node(TSNode{}); // Return null node correctly
//     };
    
//     ts::Node messageNode = findMessage(rulesNode);
    
//     if (!messageNode.isNull()) {
//         std::vector<ts::Node> children;
//         for (uint32_t j = 0; j < messageNode.getNumNamedChildren(); j++) {
//             children.push_back(messageNode.getNamedChild(j));
//         }
//         RuleStructure rs = tree1->handleRuleTypes(messageNode, children);
        
//         // Verify it's a MessageRule, not monostate
//         EXPECT_TRUE(std::holds_alternative<MessageRule>(rs.data));
        
//         if (std::holds_alternative<MessageRule>(rs.data)) {
//             MessageRule& rule = std::get<MessageRule>(rs.data);
//             // Target should be "all"
//             EXPECT_TRUE(std::holds_alternative<std::string>(rule.target));
//             if (std::holds_alternative<std::string>(rule.target)) {
//                 EXPECT_EQ(std::get<std::string>(rule.target), "all");
//             }
//         }
//     } else {
//         FAIL() << "No message rule found in the game spec";
//     }
// }

// TEST_F(TreeInterpreterTests, ParseInputChoiceRule)
// {
//     std::string newpath = tree2->getGameSpecPath("RockPaperScissors.txt");
//     size_t pos = newpath.find("bin/");
//     if (pos != std::string::npos) {
//         newpath = newpath.substr(pos);
//     }
    
//     ts::Tree tree = tree2->parseGameSpec(newpath);
//     ts::Node root_node = tree.getRootNode();
//     ts::Node rulesNode = root_node.getChildByFieldName("rules");
    
//     // Navigate to find an input_choice rule
//     // It's inside: rules -> for_statement -> parallel_for -> input_choice
//     bool foundInputChoice = false;
    
//     // Helper lambda to recursively search for input_choice nodes
//     std::function<ts::Node(ts::Node)> findInputChoice = [&](ts::Node node) -> ts::Node {
//         if (node.getType() == std::string_view("input_choice")) {
//             return node;
//         }
//         for (uint32_t i = 0; i < node.getNumNamedChildren(); i++) {
//             ts::Node result = findInputChoice(node.getNamedChild(i));
//             if (!result.isNull() && result.getType() == std::string_view("input_choice")) {
//                 return result;
//             }
//         }
//         return ts::Node(TSNode{}); // Return null node correctly
//     };
    
//     ts::Node inputChoiceNode = findInputChoice(rulesNode);
    
//     if (!inputChoiceNode.isNull()) {
//         foundInputChoice = true;
        
//         std::vector<ts::Node> children;
//         for (uint32_t i = 0; i < inputChoiceNode.getNumNamedChildren(); i++) {
//             children.push_back(inputChoiceNode.getNamedChild(i));
//         }
//         RuleStructure rs = tree2->handleRuleTypes(inputChoiceNode, children);
        
//         // Verify it's an InputChoiceRule
//         EXPECT_TRUE(std::holds_alternative<InputChoiceRule>(rs.data));
        
//         if (std::holds_alternative<InputChoiceRule>(rs.data)) {
//             InputChoiceRule& rule = std::get<InputChoiceRule>(rs.data);
//             // Verify we got a target variable
//             EXPECT_FALSE(rule.targetVar.empty());
//         }
//     }
    
//     EXPECT_TRUE(foundInputChoice) << "No input_choice rule found in the game spec";
// }

// TEST_F(TreeInterpreterTests, ParseRules)
// {   
//     std::string newpath = tree4->getGameSpecPath("RockPaperScissors.txt");
//     std::string source = tree4->retrieveFileContent(newpath);
//     ts::Tree tree = tree4->parseGameSpec(newpath);
//     GameSpecification spec = tree4->createSpecification("RockPaperScissors.txt");
//     EXPECT_EQ(spec.rules.size(), 2);
//     size_t i = 0;
//     for(auto item : spec.rules){
//         std::cout << "rule #" << i << ": " << item.data.index() << std::endl; // Changed RuleStructure from a variant to a struct; data is the field that is the variant
//         tree4->printControlStructureRuleInternals(std::make_shared<RuleStructure>(item), 0);
//         i++;
//     }
//     // GameState gs{std::make_shared<const GameSpecification>(spec)};

// }
// TEST_F(TreeInterpreterTests, ParseConfiguration){
//     GameSpecification spec = tree4->createSpecification("RockPaperScissors.txt");
//     auto setupConfigs = spec.setupConfigs;
//     IntegerConfig integerConfig = std::get<IntegerConfig>(setupConfigs["rounds"]);

//     EXPECT_EQ(spec.setupConfigs.size(), 1); //only rounds should exist
//     EXPECT_EQ(spec.name, "Rock, Paper, Scissors");
//     EXPECT_EQ(spec.audience, false);
//     EXPECT_EQ(spec.player_range.first, 2);
//     EXPECT_EQ(spec.player_range.second, 4);
//     EXPECT_EQ(integerConfig.rangeMin, 1);
//     EXPECT_EQ(integerConfig.rangeMax, 20);
// }   

// TEST_F(TreeInterpreterTests, RulesWorking){

//     GameSpecification spec = tree4->createSpecification("Rules2.game");
//     std::vector<RuleStructure> rules = spec.rules;
//     GameState gs{std::make_shared<const GameSpecification>(spec)};
//     ValueList players;

//     ValueMap player1;
//     player1["weapon"] = ValueTypeWrapper{"Rock"};
//     player1["name"] = ValueTypeWrapper{"Josh"};
//     ValueTypeWrapper player;
//     player.value = player1;
//     players.emplace_back(player);
    
//     ValueTypeWrapper playerList;
//     playerList.value = players;
//     gs.setValue("players", playerList);

//     ValueMap map;
//     map["rounds"] = ValueTypeWrapper{2};
//     ValueTypeWrapper config;
//     config.value = map;
//     gs.setValue("configuration", config);

//     RuleExecuter rule_executer{gs};
//     std::cout << "----------------------------------------------" << std::endl;
//     std::cout << "RULES SIZE: " << rules.size() << std::endl;
//     std::cout << "----------------------------------------------" << std::endl;
//     execute_rule(rules[0], rule_executer);
//     std::cout << "----------------------------------------------" << std::endl;
//     ValueList v = gs["winners"];
//     ValueTypeWrapper m = v[0].get();

//     std::cout << std::string(m["weapon"]) << std::endl;
// }   

TEST_F(TreeInterpreterTests, AssignmentRule){

    GameSpecification spec = tree4->createSpecification("Rules.game");
    std::vector<RuleStructure> rules = spec.rules;
    GameState gs{std::make_shared<const GameSpecification>(spec)};

    ValueMap map;
    map["wins"] = ValueTypeWrapper{2};
    ValueTypeWrapper config;
    config.value = map;
    gs.setValue("winner", config);

    RuleExecuter rule_executer{gs};
    std::cout << "----------------------------------------------" << std::endl;
    std::cout << "RULES SIZE: " << rules.size() << std::endl;
    std::cout << "----------------------------------------------" << std::endl;
    execute_rule(rules[0], rule_executer);
    std::cout << "----------------------------------------------" << std::endl;
    int v = static_cast<int>(gs["winner"]["wins"]);
    std::cout << v << std::endl;
    EXPECT_EQ(v, 3);
}   