#include "RuleVisitor.h"
#include "GameSpecification.h"
#include "ListOps.h"
#include <iostream>

struct MockControlStructures{
    MockControlStructures(MockGameState& state) : context(state){};

    /*Making the forEach loop take a list of statements
    as a paramater + executing those statements is a TODO, 
    the print stays in it's stead */
    void ForEach(std::vector<boost::recursive_wrapper<ValueTypeWrapper>>& list, ControlVarName key){
        auto& map = boost::variant2::get<std::unordered_map<std::string, boost::recursive_wrapper<ValueTypeWrapper>>>(context.constants.value);
        for(auto& item : list){
            map[key] = item;
            printWeapons(key);
        }
    }

    //only for testing purposes, print doesn't exist in the specification rules
    void printWeapons(Variable key){
        auto& map = boost::variant2::get<std::unordered_map<std::string, boost::recursive_wrapper<ValueTypeWrapper>>>(context.constants.value);
        ValueTypeWrapper& v = map[key].get();
        std::string name = v["name"];
        std::cout<< name << std::endl;
    }

    MockGameState& context;
};

struct MockListOperations{
    void Discard(std::vector<boost::recursive_wrapper<ValueTypeWrapper>>& list, Number int_expr){
        for(int i = 0; i < int_expr; i++){
            list.pop_back();
        }
    }
};

void RuleExecuter::operator()(const ForEach& forEach){
    MockControlStructures mock(context);
    auto& map = boost::variant2::get<std::unordered_map<std::string, boost::recursive_wrapper<ValueTypeWrapper>>>(context.constants.value);

    ListName list_name = forEach.list_name;
    ControlVarName var_name = forEach.var_name;
    StatementList statementList = forEach.statementList;
    ValueTypeWrapper& wrapper = map[list_name].get();

    std::cout << wrapper.value.index() << std::endl;

    std::vector<boost::recursive_wrapper<ValueTypeWrapper>> list = boost::variant2::get<std::vector<boost::recursive_wrapper<ValueTypeWrapper>>>(wrapper.value);
    
    mock.ForEach(list, var_name);
}

void RuleExecuter::operator()(const Extend& extend) {
    // 1. Get target list from game state
    Map* targetMap = nullptr;
    
    if (boost::variant2::holds_alternative<Map>(context.variables.value)) {
        auto& varMap = boost::variant2::get<Map>(context.variables.value);
        if (varMap.find(extend.list_name) != varMap.end()) {
            targetMap = &varMap;
        }
    }
    
    if (!targetMap && boost::variant2::holds_alternative<Map>(context.constants.value)) {
        auto& constMap = boost::variant2::get<Map>(context.constants.value);
        if (constMap.find(extend.list_name) != constMap.end()) {
            targetMap = &constMap;
        }
    }
    
    if (!targetMap) {
        throw std::runtime_error("Extend: list '" + extend.list_name + "' not found");
    }
    
    ValueTypeWrapper& targetList = (*targetMap)[extend.list_name].get();
    
    // 2. Verify it's a list
    if (!boost::variant2::holds_alternative<List>(targetList.value)) {
        throw std::runtime_error("Extend: '" + extend.list_name + "' is not a list");
    }
    
    // 3. Evaluate the expression to get source list
    ExpressionEvaluator eval(context);
    ValueTypeWrapper sourceValue = evaluateExpression(extend.expression, eval);
    
    // 4. Verify source is a list
    if (!boost::variant2::holds_alternative<List>(sourceValue.value)) {
        throw std::runtime_error("Extend: expression does not evaluate to a list");
    }
    
    // 5. Extract actual lists
    auto& targetListRef = boost::variant2::get<List>(targetList.value);
    const auto& sourceList = boost::variant2::get<List>(sourceValue.value);
    
    // 6. Call ListOperations
    ListOperations::extend(targetListRef, sourceList);
}

void RuleExecuter::operator()(const Discard& discard){
    Map* targetMap = nullptr;
    
    if (boost::variant2::holds_alternative<Map>(context.variables.value)) {
        auto& varMap = boost::variant2::get<Map>(context.variables.value);
        if (varMap.find(discard.list_name) != varMap.end()) {
            targetMap = &varMap;
        }
    }
    
    if (!targetMap && boost::variant2::holds_alternative<Map>(context.constants.value)) {
        auto& constMap = boost::variant2::get<Map>(context.constants.value);
        if (constMap.find(discard.list_name) != constMap.end()) {
            targetMap = &constMap;
        }
    }
    
    if (!targetMap) {
        throw std::runtime_error("Discard: list '" + discard.list_name + "' not found");
    }
    
    ValueTypeWrapper& targetList = (*targetMap)[discard.list_name].get();
    
    // 2. Verify it's a list
    if (!boost::variant2::holds_alternative<List>(targetList.value)) {
        throw std::runtime_error("Discard: '" + discard.list_name + "' is not a list");
    }
    
    // 3. Evaluate count expression
    ExpressionEvaluator eval(context);
    ValueTypeWrapper countValue = evaluateExpression(discard.expression, eval);
    
    // 4. Verify count is an integer
    if (!boost::variant2::holds_alternative<int>(countValue.value)) {
        throw std::runtime_error("Discard: count expression does not evaluate to int");
    }
    
    // 5. Extract values
    auto& listRef = boost::variant2::get<List>(targetList.value);
    int count = boost::variant2::get<int>(countValue.value);
    
    // 6. Call ListOperations
    ListOperations::discard(count, listRef);
}

//doesn't handle arguments currently



void RuleExecuter::operator()(std::monostate mono){}







void execute_statement(RuleStructure& structure, RuleExecuter& exec){
    auto perform_visit = [&](auto& arg){
        exec(arg);
    };
    std::visit(perform_visit, structure);
}


