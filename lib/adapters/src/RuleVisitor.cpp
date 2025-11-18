#include "RuleVisitor.h"
#include "GameSpecification.h"
#include <iostream>


MockGameState::MockGameState(const ValueTypeWrapper& c){
    constants = c;
}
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
    void Discard(std::vector<boost::recursive_wrapper<ValueTypeWrapper>>& list, Integer int_expr){
        for(int i = 0; i < int_expr; i++){
            list.pop_back();
        }
    }
};

ValueTypeWrapper& MockGameState::operator[](std::string key){
    try{
        ValueType& stateMap = state.value;
        auto actualizedStateMap = boost::variant2::get_if<std::unordered_map<std::string, boost::recursive_wrapper<ValueTypeWrapper>>>(&stateMap);
        if(actualizedStateMap->contains(key)){
            // ValueTypeWrapper& wrapper = actualizedStateMap[key].get();
            ValueTypeWrapper& v = state[key];
            return v;

        }else{

            ValueTypeWrapper& v = constants[key];
            return v;
        }

    }catch(int errorCode){
        std::cout << "Error in getting value from MockGameState: " << errorCode << std::endl;
    }
}

ValueTypeWrapper ExpressionEvaluator::operator()(const ArgumentListExpression& structure){
    return ValueTypeWrapper();
}
ValueTypeWrapper ExpressionEvaluator::operator()(std::monostate mono){
    return ValueTypeWrapper();
}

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



//doesn't handle arguments currently
std::optional<ValueTypeWrapper> handleBuiltIn(BuiltIn method_name, ValueTypeWrapper& value){
    std::cout << "handleBuiltIn called! " << std::endl;
    if(method_name == "size"){
        auto list = boost::variant2::get_if<std::vector<boost::recursive_wrapper<ValueTypeWrapper>>>(&(value.value));
        int x = list->size();
        ValueTypeWrapper v(x);
        return v;
    }else{
        return std::nullopt;
    }
} 

ValueTypeWrapper ExpressionEvaluator::operator()(const IdentifierExpression& structure){
    std::cout << "IdentifierExpression visited! " << std::endl;
    std::string key = structure;
    MockGameState& c = *context;
    ValueTypeWrapper& v = c[key];
    return v;

}

ValueTypeWrapper ExpressionEvaluator::operator()(const CompoundExpression& structure){
    std::vector<IdentifierExpression> list = structure.exprs;
    assert(list.size() > 1);
    MockGameState& gameContext = *context;
    ValueTypeWrapper curr;
    bool hasValue = false;
    for(IdentifierExpression identifier : list){
        if(!hasValue)
            curr = gameContext[identifier];
        else
            curr = curr[identifier];
    }
    return curr;
}


void RuleExecuter::operator()(std::monostate mono){}



ValueTypeWrapper ExpressionEvaluator::operator()(const CallingExpression& structure){
    std::cout << "CallingExpression visited! " << std::endl;
    std::shared_ptr<Expression> base_expr = structure.base_expr;

    BuiltIn method_name = structure.method_name;
    ArgumentListExpression args = structure.list;
    args.empty = true;

    if(args.empty){
        ValueTypeWrapper reducedExpression = evaluateExpression(*base_expr, *this);
        std::optional<ValueTypeWrapper> methodReturn = handleBuiltIn(method_name, reducedExpression);

        if(methodReturn.has_value())
            return methodReturn.value();

        ValueTypeWrapper failed;
        return failed;

    }else{   
        /*this else block will handle the case 
        where there are arguments, stil TODO*/
        ValueTypeWrapper emptyValue; 
        emptyValue.value = std::monostate();
        return emptyValue;
    } 
}



ExpressionEvaluator::ExpressionEvaluator(MockGameState& gs){
    context = std::make_shared<MockGameState>(gs);
}

void execute_statement(RuleStructure& structure, RuleExecuter& exec){
    auto perform_visit = [&](auto& arg){
        exec(arg);
    };
    std::visit(perform_visit, structure);
}

ValueTypeWrapper evaluateExpression(Expression expression, ExpressionEvaluator& exec){
    std::cout<< "evaluateExpression called! " << std::endl;
    auto perform_visit = [&](auto& arg) -> ValueTypeWrapper{
        return exec(arg);
    };
    ExpressionType structure = expression.type;
    return std::visit(perform_visit, structure);
}

