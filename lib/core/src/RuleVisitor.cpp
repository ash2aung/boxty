#include "RuleVisitor.h"
#include "GameSpecification.h"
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



void RuleExecuter::operator()(const ControlStructs::ForEach& rule){
    ControlStructures controlStructure; // TODO: Comment me out and uncomment the next line
    // ControlStructures controlStructure(context);

    ListName expression = rule.expression_;

    auto& map = boost::variant2::get<std::unordered_map<std::string, boost::recursive_wrapper<ValueTypeWrapper>>>(context.constants.value);
    ValueTypeWrapper& wrapper = map[expression].get();
    std::cout << wrapper.value.index() << std::endl;
    std::vector<boost::recursive_wrapper<ValueTypeWrapper>> expressionList = boost::variant2::get<std::vector<boost::recursive_wrapper<ValueTypeWrapper>>>(wrapper.value);
    
    controlStructure.forEach(expressionList, rule.identifier_, rule.ruleList_);
}

void RuleExecuter::operator()(const ControlStructs::Match& rule) {
    ControlStructures controlStructure; // TODO: Comment me out and uncomment the next line
    // ControlStructures controlStructure(context);

    controlStructure.match(rule.expression_, rule.candidates_);
}

void RuleExecuter::operator()(const ControlStructs::Loop& rule) {
    ControlStructures controlStructure; // TODO: Comment me out and uncomment the next line
    // ControlStructures controlStructure(context);

    controlStructure.loop(rule.loopCondition_, rule.ruleList_);
}

void RuleExecuter::operator()(const ControlStructs::ParallelForEach& rule) {
    ControlStructures controlStructure; // TODO: Comment me out and uncomment the next line
    // ControlStructures controlStructure(context);

    // Strip away the second part of the pair in ruleList_
    Rules ruleList;
    for (auto& rule : rule.ruleList_) {
        ruleList.push_back(rule.first);
    }

    controlStructure.forEach(rule.expression_, rule.identifier_, ruleList); // TODO: Change me to call parallelForEach
}



//doesn't handle arguments currently



void RuleExecuter::operator()(std::monostate mono){}







void execute_statement(RuleStructure& structure, RuleExecuter& exec){
    auto perform_visit = [&](auto& arg){
        exec(arg);
    };
    std::visit(perform_visit, structure.data);
}


