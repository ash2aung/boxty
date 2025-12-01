#include "RuleVisitor.h"
#include "ListOps.h"
#include "ControlStructures.h"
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


RuleExecuter::RuleExecuter(GameState& new_context) : context(new_context), evaluator(new_context){
}


void RuleExecuter::operator()(const InputVoteRule& rule) {
    std::cout << "[EXEC] Executing Input Vote Rule" << std::endl;
    std::cout << "  Target Var: " << rule.targetVar << std::endl;
}

void RuleExecuter::operator()(const Extend& extend) {
    ValueTypeWrapper& variables = context.getVariables();
    
    if (!boost::variant2::holds_alternative<Map>(variables.value)) {
        throw std::runtime_error("Extend: Variables is not a map");
    }
    
    Map& varMap = boost::variant2::get<Map>(variables.value);
    if (varMap.find(extend.list_name) == varMap.end()) {
        throw std::runtime_error("Extend: list '" + extend.list_name + "' not found");
    }
    
    ValueTypeWrapper& targetList = varMap[extend.list_name].get();
    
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
    ValueTypeWrapper& variables = context.getVariables();
    
    if (!boost::variant2::holds_alternative<Map>(variables.value)) {
        throw std::runtime_error("Discard: Variables is not a map");
    }
    Map& varMap = boost::variant2::get<Map>(variables.value);
    if (varMap.find(discard.list_name) == varMap.end()) {
        throw std::runtime_error("Discard: list '" + discard.list_name + "' not found");
    }
    
    ValueTypeWrapper& targetList = varMap[discard.list_name].get();
    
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

void 
RuleExecuter::operator()(const ControlStructs::ForEach& rule) {
    ControlStructures controlStructure(std::make_shared<GameState>(context), this);

    ListName expression = rule.expression_;

    auto& map = boost::variant2::get<ValueMap>(context.getSpec().constants.value);
    const ValueTypeWrapper& wrapper = map.at(expression).get();
    std::cout << wrapper.value.index() << std::endl;
    ValueList expressionList = boost::variant2::get<ValueList>(wrapper.value);
    
    controlStructure.forEach(expressionList, rule.identifier_, rule.ruleList_);
}


void
RuleExecuter::operator()(const ControlStructs::Match& rule) {
    ControlStructures controlStructure(std::make_shared<GameState>(context), this);

    controlStructure.match(rule.expression_, rule.candidates_);
}

void
RuleExecuter::operator()(const ControlStructs::Loop& rule) {
    ControlStructures controlStructure(std::make_shared<GameState>(context), this);

    controlStructure.loop(rule.loopCondition_, rule.ruleList_);
}

void
RuleExecuter::operator()(const ControlStructs::ParallelForEach& rule) {
    ControlStructures controlStructure(std::make_shared<GameState>(context), this);

    auto& map = boost::variant2::get<ValueMap>(context.getSpec().constants.value);
    const ValueTypeWrapper& wrapper = map.at(rule.expression_).get();
    std::cout << wrapper.value.index() << std::endl;
    ValueList expressionList = boost::variant2::get<ValueList>(wrapper.value);

    // TODO: Current implementation doesn't have ParallelForEach working
    {
        // Strip away the second part of the pair in ruleList_
        Rules ruleList;
        for (auto& rule : rule.ruleList_) {
            ruleList.push_back(rule.first);
        }

        controlStructure.forEach(expressionList, rule.identifier_, ruleList);
    }

    // controlStructure.parallelForEach(expressionList, rule.identifier_, rule.ruleList_);
}

// stubs
void RuleExecuter::operator()(std::monostate mono) {}

void execute_rule(RuleStructure& structure, RuleExecuter& exec) {
    std::visit(exec, structure.data);
}