#include "RuleVisitor.h"
#include "GameSpecification.h"
#include <iostream>







// struct MockControlStructures{
//     MockControlStructures(std::shared_ptr<GameState> state) : context(state){};

//     /*Making the forEach loop take a list of statements
//     as a paramater + executing those statements is a TODO, 
//     the print stays in it's stead */
//     void ForEach(std::vector<boost::recursive_wrapper<ValueTypeWrapper>>& list, ControlVarName key){
        
//         for(auto& item : list){
//             map[key] = item;
//             printWeapons(key);
//         }
//     }

//     //only for testing purposes, print doesn't exist in the specification rules
//     void printWeapons(Variable key){
//         auto& map = boost::variant2::get<std::unordered_map<std::string, boost::recursive_wrapper<ValueTypeWrapper>>>(context.constants.value);
//         ValueTypeWrapper& v = map[key].get();
//         std::string name = v["name"];
//         std::cout<< name << std::endl;
//     }

//     GameState& context;
// };

// struct MockListOperations{
//     void Discard(std::vector<boost::recursive_wrapper<ValueTypeWrapper>>& list, Number int_expr){
//         for(int i = 0; i < int_expr; i++){
//             list.pop_back();
//         }
//     }
// };



void RuleExecuter::operator()(const ForEach& forEach){
    // MockControlStructures mock(context);

    ListName list_name = forEach.list_name;
    ControlVarName var_name = forEach.var_name;
    StatementList statementList = forEach.statementList;
    ValueTypeWrapper& wrapper = (*context)[list_name];

    std::cout << wrapper.value.index() << std::endl;

    std::vector<boost::recursive_wrapper<ValueTypeWrapper>> list = boost::variant2::get<std::vector<boost::recursive_wrapper<ValueTypeWrapper>>>(wrapper.value);
    
    // mock.ForEach(list, var_name);
}



//doesn't handle arguments currently



void RuleExecuter::operator()(std::monostate mono){}




RuleExecuter::RuleExecuter(std::shared_ptr<GameState> new_context) : context(std::move(new_context)){
}




void execute_statement(RuleStructure& structure, RuleExecuter& exec){
    auto perform_visit = [&](auto& arg){
        exec(arg);
    };
    std::visit(perform_visit, structure);
}


