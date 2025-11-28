#include "ExpressionEval.h"
#include <iostream>
#include <spdlog/spdlog.h>

MockGameState::MockGameState(const ValueTypeWrapper& c){
    constants = c;
    ValueType vt = std::unordered_map<std::string, boost::recursive_wrapper<ValueTypeWrapper>>();
        variables = vt;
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


ValueTypeWrapper ExpressionEvaluator::operator()(const ArgumentListExpression& structure){
    return ValueTypeWrapper();
}
ValueTypeWrapper ExpressionEvaluator::operator()(std::monostate mono){
    return ValueTypeWrapper();
}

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
        return emptyValue;
    } 
}

ValueTypeWrapper ExpressionEvaluator::operator()(const StringLiteralExpression& structure){
    if (structure.interpolations.empty()) {
        ValueTypeWrapper result(structure.rawText);
        return result;
    }
    
    std::string interpolated = interpolateString(structure.rawText, structure.interpolations, *this);
    ValueTypeWrapper result(interpolated);
    return result;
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