#include "RuleVisitor.h"
#include "ListOps.h"
#include <iostream>


// message 
void RuleExecuter::operator()(const MessageRule& rule) {
    std::cout << "[EXEC] Executing Message Rule" << std::endl;
    
    if (std::holds_alternative<std::string>(rule.target)) {
        std::cout << "  Target: " << std::get<std::string>(rule.target) << std::endl;
    } else {
        std::cout << "  Target: [Expression]" << std::endl;
    }
    std::cout << "  Content: [Expression]" << std::endl;
    
    /* in the real version, it would be would:
       1. Evaluate rule.target -> List<Player>
       2. Evaluate rule.content -> String
       3. Call IOManager::send(...)
    */
}

// inputs
void RuleExecuter::operator()(const InputChoiceRule& rule) {
    std::cout << "[EXEC] Executing Input Choice Rule" << std::endl;
    std::cout << "  Player Var: " << rule.player << std::endl;
    std::cout << "  Target Var: " << rule.targetVar << std::endl;
    // in real version: generate InputChoice object and send to GameEngine
}

void RuleExecuter::operator()(const InputTextRule& rule) {
    std::cout << "[EXEC] Executing Input Text Rule" << std::endl;
    std::cout << "  Player Var: " << rule.player << std::endl;
    std::cout << "  Target Var: " << rule.targetVar << std::endl;
}

void RuleExecuter::operator()(const InputRangeRule& rule) {
    std::cout << "[EXEC] Executing Input Range Rule" << std::endl;
    std::cout << "  Player Var: " << rule.player << std::endl;
    std::cout << "  Range: " << rule.range.first << " to " << rule.range.second << std::endl;
}


RuleExecuter::RuleExecuter(std::shared_ptr<GameState> new_context) : context(std::move(new_context)){
}


void RuleExecuter::operator()(const InputVoteRule& rule) {
    std::cout << "[EXEC] Executing Input Vote Rule" << std::endl;
    std::cout << "  Target Var: " << rule.targetVar << std::endl;
}
// stubs

void RuleExecuter::operator()(const Extend& extend) {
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
    
    if (!boost::variant2::holds_alternative<List>(targetList.value)) {
        throw std::runtime_error("Extend: '" + extend.list_name + "' is not a list");
    }
    
    ExpressionEvaluator eval(context);
    ValueTypeWrapper sourceValue = evaluateExpression(extend.expression, eval);
    
    if (!boost::variant2::holds_alternative<List>(sourceValue.value)) {
        throw std::runtime_error("Extend: expression does not evaluate to a list");
    }
    
    auto& targetListRef = boost::variant2::get<List>(targetList.value);
    const auto& sourceList = boost::variant2::get<List>(sourceValue.value);
    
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
    
    if (!boost::variant2::holds_alternative<List>(targetList.value)) {
        throw std::runtime_error("Discard: '" + discard.list_name + "' is not a list");
    }
    
    ExpressionEvaluator eval(context);
    ValueTypeWrapper countValue = evaluateExpression(discard.expression, eval);
    
    if (!boost::variant2::holds_alternative<int>(countValue.value)) {
        throw std::runtime_error("Discard: count expression does not evaluate to int");
    }
    
    auto& listRef = boost::variant2::get<List>(targetList.value);
    int count = boost::variant2::get<int>(countValue.value);
    
    ListOperations::discard(count, listRef);
}

void RuleExecuter::operator()(std::monostate mono) {}

void RuleExecuter::operator()(const ForEach& structure) { 
    std::cout << "[Warning] ForEach not implemented yet.\n"; 
}

void execute_statement(RuleStructure& structure, RuleExecuter& exec) {
    std::visit(exec, structure);
}


