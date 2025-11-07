#include "RuleVisitor.h"
#include "GameSpecification.h"
#include <iostream>

struct MockControlStructures{
    MockControlStructures(MockGameState& state) : context(state){};

    void ForEach(std::vector<boost::recursive_wrapper<ValueTypeWrapper>> list, ControlVarName key){
        auto map = boost::variant2::get<std::unordered_map<std::string, boost::recursive_wrapper<ValueTypeWrapper>>>(context.constants.value);
        for(auto& item : list){
            map[key] = item;
            std::string name = boost::variant2::get<std::string>(map[key].get()["name"].value);
            std::cout<< name << std::endl;
        }
    }

    MockGameState& context;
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

