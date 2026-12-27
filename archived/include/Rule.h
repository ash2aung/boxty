#include <unordered_map>
#include <string>
#include <functional>
#include "GameSpecification.h"
class Rule{
    public:
        Rule();
        bool undecided;
        std::function<Rule*(boost::recursive_wrapper<ValueTypeWrapper>&, Rule*)> action;
};