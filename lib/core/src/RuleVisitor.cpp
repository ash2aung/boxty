#include "RuleVisitor.h"
#include <iostream>


RuleExecuter::RuleExecuter(std::shared_ptr<GameState> new_context) 
    : context(std::move(new_context)) { }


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

void 
RuleExecuter::operator()(const ControlStructs::ForEach& rule) {
    ControlStructures controlStructure(context);

    ListName expression = rule.expression_;

    auto& map = boost::variant2::get<ValueMap>(context->getSpec().constants.value);
    const ValueTypeWrapper& wrapper = map.at(expression).get();
    std::cout << wrapper.value.index() << std::endl;
    std::vector<boost::recursive_wrapper<ValueTypeWrapper>> expressionList = boost::variant2::get<std::vector<boost::recursive_wrapper<ValueTypeWrapper>>>(wrapper.value);
    
    controlStructure.forEach(expressionList, rule.identifier_, rule.ruleList_);
}

void
RuleExecuter::operator()(const ControlStructs::Match& rule) {
    ControlStructures controlStructure(context);

    controlStructure.match(rule.expression_, rule.candidates_);
}

void
RuleExecuter::operator()(const ControlStructs::Loop& rule) {
    ControlStructures controlStructure(context);

    controlStructure.loop(rule.loopCondition_, rule.ruleList_);
}

void
RuleExecuter::operator()(const ControlStructs::ParallelForEach& rule) {
    ControlStructures controlStructure(context);

    // TODO: Current implementation doesn't have ParallelForEach working
    {
        // Strip away the second part of the pair in ruleList_
        Rules ruleList;
        for (auto& rule : rule.ruleList_) {
            ruleList.push_back(rule.first);
        }

        auto& map = boost::variant2::get<ValueMap>(context->getSpec().constants.value);
        const ValueTypeWrapper& wrapper = map.at(rule.expression_).get();
        std::cout << wrapper.value.index() << std::endl;
        std::vector<boost::recursive_wrapper<ValueTypeWrapper>> expressionList = boost::variant2::get<std::vector<boost::recursive_wrapper<ValueTypeWrapper>>>(wrapper.value);

        controlStructure.forEach(expressionList, rule.identifier_, ruleList);
    }

    // controlStructure.parallelForEach(rule.expression_, rule.identifier_, rule.ruleList_);
}

// stubs
void RuleExecuter::operator()(std::monostate mono) {}

void execute_rule(RuleStructure& structure, RuleExecuter& exec) {
    std::visit(exec, structure.data);
}



