#include <unordered_map>
#include <string>
#include <functional>
#include "GameSpecification.h"
class Rules{
    
    std::unordered_map<std::string, std::function<void(ValueTypeWrapper)>> loops;
};