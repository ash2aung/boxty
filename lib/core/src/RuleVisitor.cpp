#include "RuleVisitor.h"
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
// stubs
void RuleExecuter::operator()(std::monostate mono) {}

void RuleExecuter::operator()(const ForEach& structure) { 
    std::cout << "[Warning] ForEach not implemented yet.\n"; 
}

void execute_rule(RuleStructure& structure, RuleExecuter& exec) {
    std::visit(exec, structure);
}

// void RuleExecuter::setUpExpressionEvaluator(){
//     evaluator = ExpressionEvaluator(context);
// }


