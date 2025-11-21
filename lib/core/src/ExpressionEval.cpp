#include "ExpressionEval.h"
#include <iostream>

MockGameState::MockGameState(const ValueTypeWrapper& c){
    constants = c;
}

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


std::vector<ValueTypeWrapper> handleArgumentList(const ArgumentList& structure, ExpressionEvaluator& eval){
    std::cout << "handleArgumentList called! " << std::endl;
    std::vector<ValueTypeWrapper> list;
    for(auto item : structure.base_expr){
        Expression expr = *item;
        ValueTypeWrapper value = evaluateExpression(expr, eval);
        list.emplace_back(std::move(value));
    }
    return list;
}


ValueTypeWrapper ExpressionEvaluator::operator()(std::monostate mono){
    return ValueTypeWrapper();
}


std::optional<ValueTypeWrapper> handleBuiltIn(BuiltIn method_name, ValueTypeWrapper& callee, std::vector<ValueTypeWrapper> args){
    std::cout << "handleBuiltIn called! " << std::endl;
    if(method_name == "size"){
        ValueList list = callee; //implicit conversion to list
        int x = list.size();
        ValueTypeWrapper v(x);
        return v;

    }else if(method_name == "upfrom"){
        assert(args.size() == 1);
        int limit = static_cast<int>(callee);
        ValueTypeWrapper arg1 = args[0];
        int curr = static_cast<int>(arg1);

        ValueList ret_list;
        for(curr; curr <= limit;  curr++){
            ret_list.emplace_back(ValueTypeWrapper{curr});
        }
        return ValueTypeWrapper(ret_list);
        
    }else{
        return std::nullopt;
    }
} 

//winners
ValueTypeWrapper ExpressionEvaluator::operator()(const IdentifierExpression& structure){
    std::cout << "IdentifierExpression visited! " << std::endl;
    std::string key = structure;
    MockGameState& c = *context;
    ValueTypeWrapper& v = c[key];
    return v;
}

ValueTypeWrapper ExpressionEvaluator::operator()(const CompoundExpression& structure){
    std::cout << "CompoundExpression visited! " << std::endl;
    std::vector<IdentifierExpression> list = structure.exprs;
    assert(list.size() > 1);
    MockGameState& gameContext = *context;
    ValueTypeWrapper curr;
    bool hasValue = false;
    for(IdentifierExpression identifier : list){
        if(!hasValue){
            curr = gameContext[identifier];
            hasValue = true;
        }
        else
            curr = curr[identifier];
    }
    return curr;
}

ValueTypeWrapper ExpressionEvaluator::operator()(const Number& structure){
    ValueTypeWrapper reduced_expr;
    reduced_expr.value = structure;
    return reduced_expr;
}


ValueTypeWrapper ExpressionEvaluator::operator()(const CallingExpression& structure){
    std::cout << "CallingExpression visited! " << std::endl;
    std::shared_ptr<Expression> base_expr = structure.base_expr;

    BuiltIn method_name = structure.method_name;
    ArgumentList arg_list = structure.list;

    ValueTypeWrapper reducedExpression = evaluateExpression(*base_expr, *this);
    std::vector<ValueTypeWrapper> args = handleArgumentList(arg_list, *this);

    std::optional<ValueTypeWrapper> methodReturn = handleBuiltIn(method_name, reducedExpression, args);

    if(methodReturn.has_value())
        return methodReturn.value();

    ValueTypeWrapper failed;
    return failed;
}

ExpressionEvaluator::ExpressionEvaluator(MockGameState& gs){
    context = std::make_shared<MockGameState>(gs);
}

ValueTypeWrapper evaluateExpression(Expression expression, ExpressionEvaluator& exec){
    std::cout<< "evaluateExpression called! " << std::endl;
    auto perform_visit = [&](auto& arg) -> ValueTypeWrapper{
        return exec(arg);
    };
    ExpressionType structure = expression.type;
    return std::visit(perform_visit, structure);
}