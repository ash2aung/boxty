#include "ExpressionEval.h"
#include <iostream>
#include <spdlog/spdlog.h>

// MockGameState::MockGameState(const ValueTypeWrapper& c){
//     constants = c;
//    ValueType vt = std::unordered_map<std::string, boost::recursive_wrapper<ValueTypeWrapper>>();
//        variables = vt;
// }

// void MockGameState::setValue(std::string key, ValueTypeWrapper& v){
//     state[key] = v;
//     std::cout<< "Key: " << key << " set " << std::endl;
// }

// ValueTypeWrapper& MockGameState::operator[](std::string key){
//     try{
//         ValueType& stateMap = state.value;
//         auto actualizedStateMap = boost::variant2::get_if<std::unordered_map<std::string, boost::recursive_wrapper<ValueTypeWrapper>>>(&stateMap);
//         if(actualizedStateMap->contains(key)){
//             // ValueTypeWrapper& wrapper = actualizedStateMap[key].get();
//             ValueTypeWrapper& v = state[key];
//             return v;
//         }else{

//             ValueTypeWrapper& v = constants[key];
//             return v;
//         }

//     }catch(int errorCode){
//         std::cout << "Error in getting value from MockGameState: " << errorCode << std::endl;
//     }
// }

//handle arguments inside expression that called methods, e.g: item.name(true)
std::vector<ValueTypeWrapper> handleArgumentList(const ArgumentList& structure, ExpressionEvaluator& eval){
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

//helper method for evaluating expressions that use collect, e.g: list.collect(player, player.name == "Fred")
std::optional<ValueTypeWrapper> ExpressionEvaluator::handleCollect(ValueTypeWrapper& callee, ArgumentList args){
    ValueList calleeList = callee;
    ValueList returnList;
    GameState& c = *context;
    Expression keyExpr = *(args.base_expr[0]);
    std::string key = std::get<IdentifierExpression>(keyExpr.type);
    for(auto item : calleeList){
        c.setValue(key, item.get());
        bool insert = static_cast<bool>(evaluateExpression(*args.base_expr[1], *this));
        if(insert)
            returnList.emplace_back(item);
    }
    ValueTypeWrapper returnValue;
    returnValue.value = returnList;
    return returnValue;
}

//helper method for evaluating expressions that use contains, e.g: list.contains("373")
std::optional<ValueTypeWrapper> ExpressionEvaluator::handleContains(ValueTypeWrapper& callee, ArgumentList args){
    ValueList calleeList = callee;
    std::vector<ValueTypeWrapper> arg_list = handleArgumentList(args, *this);
    assert(arg_list.size() == 1);
    
    bool contains = false;
    ValueTypeWrapper arg = arg_list[0];
    for(auto item : calleeList){
        if(item == arg)
            contains = true;
    }
    ValueTypeWrapper returnValue;
    returnValue.value = contains;
    return returnValue;
}

//helper method for evaluating expressions that use upfrom(..), e.g: rounds.upfrom(1)
std::optional<ValueTypeWrapper> ExpressionEvaluator::handleUpFrom(ValueTypeWrapper& callee, ArgumentList args){
     std::vector<ValueTypeWrapper> arg_list = handleArgumentList(args, *this);
        assert(arg_list.size() == 1);
        int limit = static_cast<int>(callee);
        ValueTypeWrapper arg1 = arg_list[0];
        int curr = static_cast<int>(arg1);
        ValueList ret_list;
        for(curr; curr <= limit;  curr++){
            ret_list.emplace_back(ValueTypeWrapper{curr});
        }
        return ValueTypeWrapper(ret_list);
}

//helper method for evaluating expressions that use size, e.g: list.size()
std::optional<ValueTypeWrapper> ExpressionEvaluator::handleSize(ValueTypeWrapper& callee, ArgumentList args){
     ValueList list = callee; //implicit conversion to list
    int x = list.size();
    ValueTypeWrapper v(x);
    return v;
}


 
//helper method for evaluating expressions that use any kind of built in method, e.g: list.size()
std::optional<ValueTypeWrapper> ExpressionEvaluator::handleBuiltIn(BuiltIn method_name, ValueTypeWrapper& callee, ArgumentList args){
    if(method_name == "size"){
       return(handleSize(callee, args));
    }else if(method_name == "upfrom"){
        return(handleUpFrom(callee, args));
    }else if(method_name == "contains"){
        return(handleContains(callee, args));
    }else if(method_name == "collect"){
        return(handleCollect(callee, args));
    }else{
        return std::nullopt;
    }
} 


ValueTypeWrapper ExpressionEvaluator::operator()(const IdentifierExpression& structure){
    std::string key = structure;
    GameState& c = *context;
    ValueTypeWrapper& v = c[key];
    return v;
}

//used to evaluate expressions like thing.name
ValueTypeWrapper ExpressionEvaluator::operator()(const CompoundExpression& structure){
    std::vector<IdentifierExpression> list = structure.exprs;
    assert(list.size() > 1);
    GameState& gameContext = *context;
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

//used to evaluate negated expressions like: !expression
ValueTypeWrapper ExpressionEvaluator::operator()(const NegatedExpression& structure){
    std::shared_ptr<Expression> base = structure.base;
    ValueTypeWrapper b = evaluateExpression(*base, *this);
    bool negated = !(static_cast<bool>(b));
    ValueTypeWrapper wrapper;
    wrapper.value = negated;
    return wrapper;
}

/*used to evaluate expression result in booleans like 
expressions using ||, or =
*/
ValueTypeWrapper ExpressionEvaluator::operator()(const BooleanExpression& structure){
    std::shared_ptr<Expression> left_hand = structure.lefthand;
    std::shared_ptr<Expression> right_hand = structure.righthand;
    std::string centerOperator = structure._operator;

     if(centerOperator == "="){
        ValueTypeWrapper left = evaluateExpression(*left_hand, *this);
        ValueTypeWrapper right = evaluateExpression(*right_hand, *this);
        bool equal = false;
        if(left == right)
            equal = true;
        return ValueTypeWrapper(equal); 
    }else if(centerOperator == "||"){
        ValueTypeWrapper left = evaluateExpression(*left_hand, *this);
        ValueTypeWrapper right = evaluateExpression(*right_hand, *this);
        bool booleanLeft = static_cast<bool>(left);
        bool booleanRight = static_cast<bool>(right);
        return ValueTypeWrapper((booleanLeft || booleanRight)); 

    }else{
        return ValueTypeWrapper{};
    }
}

//used to evaluate expressions that contain +, could add support for handling - (minus) too
ValueTypeWrapper ExpressionEvaluator::operator()(const MathExpression& structure){
    std::shared_ptr<Expression> left_hand = structure.lefthand;
    std::shared_ptr<Expression> right_hand = structure.righthand;
    std::string centerOperator = structure._operator;

     if(centerOperator == "+"){
        ValueTypeWrapper left = evaluateExpression(*left_hand, *this);
        ValueTypeWrapper right = evaluateExpression(*right_hand, *this);
        int leftNumber = static_cast<int>(left);
        int rightNumber = static_cast<int>(right);
        return ValueTypeWrapper{leftNumber+rightNumber};
    }else{
        return ValueTypeWrapper{};
    }
}

//used to evaluate expression containing just number and nothing more
ValueTypeWrapper ExpressionEvaluator::operator()(const Number& structure){
    ValueTypeWrapper reduced_expr;
    reduced_expr.value = structure;
    return reduced_expr;
}

//used to evaluate expression containing just a boolean and nothing more
ValueTypeWrapper ExpressionEvaluator::operator()(const Boolean& structure){
    ValueTypeWrapper reduced_expr;
    reduced_expr.value = structure;
    return reduced_expr;
}

//used to evaluate expresssions of the form base_expression.size(list_of_args)
ValueTypeWrapper ExpressionEvaluator::operator()(const CallingExpression& structure){
    std::shared_ptr<Expression> base_expr = structure.base_expr;

    BuiltIn method_name = structure.method_name;
    ArgumentList arg_list = structure.list;

    ValueTypeWrapper reducedExpression = evaluateExpression(*base_expr, *this);
    // std::vector<ValueTypeWrapper> args = handleArgumentList(arg_list, *this);
    std::optional<ValueTypeWrapper> methodReturn = handleBuiltIn(method_name, reducedExpression, arg_list);

    if(methodReturn.has_value())
        return methodReturn.value();
    ValueTypeWrapper failed;
    return failed;
}

// ExpressionEvaluator::ExpressionEvaluator(MockGameState& gs, GameState& state){
//     context = std::make_shared<MockGameState>(gs);
//     sharedContext = std::make_shared<GameState>(state);
// }
// ExpressionEvaluator::ExpressionEvaluator(MockGameState& gs){
//     context = std::make_shared<MockGameState>(gs);
// }
ValueTypeWrapper ExpressionEvaluator::operator()(const StringLiteralExpression& structure){
    if (structure.interpolations.empty()) {
        ValueTypeWrapper result(structure.rawText);
        return result;
    }
    
    std::string interpolated = interpolateString(structure.rawText, structure.interpolations, *this);
    ValueTypeWrapper result(interpolated);
    return result;
}

ExpressionEvaluator::ExpressionEvaluator(GameState& gs){
    context = std::make_shared<GameState>(gs);
}

ValueTypeWrapper evaluateExpression(Expression expression, ExpressionEvaluator& exec){
    auto perform_visit = [&](auto& arg) -> ValueTypeWrapper{
        return exec(arg);
    };
    ExpressionType structure = expression.type;
    return std::visit(perform_visit, structure);
}

std::string interpolateString(const std::string& rawText, 
                              const std::vector<std::pair<size_t, std::string>>& interpolations,
                              ExpressionEvaluator& eval) {
    std::string result = rawText;
    
    // Process interpolations in reverse order to maintain positions
    for (auto it = interpolations.rbegin(); it != interpolations.rend(); ++it) {
        const auto& [pos, identifier] = *it;
        
        
        // Check if it's a compound expression (player.name)
        ValueTypeWrapper value;
        try {
            if (identifier.find('.') != std::string::npos) {
                std::vector<std::string> parts;
                std::stringstream ss(identifier);
                std::string part;
                while (std::getline(ss, part, '.')) {
                    parts.push_back(part);
                }
                
                CompoundExpression compoundExpr;
                compoundExpr.exprs = parts;
                value = eval(compoundExpr);
            } else {
                IdentifierExpression idExpr = identifier;
                value = eval(idExpr);
            }
            
            std::string valueStr = ValueTypeWrapper::toString(value);
            std::string placeholder = "{" + identifier + "}";
            size_t placeholderPos = result.find(placeholder, pos);

            if (placeholderPos != std::string::npos) {
                result.replace(placeholderPos, placeholder.length(), valueStr);
            } else {
                throw std::runtime_error("interpolateString: Could not replace placeholder " + placeholder);
            }
        } catch (const std::exception& e) {
            throw std::runtime_error(std::string("Error evaluating interpolation: ") + e.what());
        }
    }
    
    return result;
}