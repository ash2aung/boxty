#include <variant>
#include <unordered_map>
#include <vector>
#include <functional>
#include <string>
#include <vector>
#include <memory> 
#include <functional>
#include <boost/variant2/variant.hpp>
#include <boost/variant/recursive_wrapper.hpp>

struct VariableValue;
using VariableValueType = std::variant<
      int,
      double,
      bool,
      std::string,
      std::vector<std::string>,
      std::vector<std::shared_ptr<VariableValue>>,             
      std::unordered_map<std::string, std::shared_ptr<VariableValue>>,
      std::unordered_map<std::string, std::string>
  >; 

struct VariableValue {
    std::unordered_map<std::string, VariableValueType> value;
};


struct Value;
struct ValueTypeWrapper;

 using ValueType = boost::variant2::variant<
    int,
    double,
    bool,
    std::string,
    std::vector<std::string>,
    std::unordered_map<std::string, std::string>, 
    std::vector<boost::recursive_wrapper<ValueTypeWrapper>>,   
    std::unordered_map<std::string, boost::recursive_wrapper<ValueTypeWrapper>>
  >; 

struct ValueTypeWrapper{
    
    ValueType value;
    // std::shared_ptr<ValueTypeWrapper> operator[](int index);
    ValueTypeWrapper& operator[](int index);
    ValueTypeWrapper& operator[](std::string key);
    ValueTypeWrapper& operator=(ValueType other_value);
    operator std::string();
    ValueTypeWrapper() = default; 
    ValueTypeWrapper(ValueType value);
};

struct GameSpecification{
    GameSpecification();
    std::string name; 
    std:: pair<int, int> num_rounds;
    std::pair<int, int> player_range;
    bool audience;
    bool public_voting;
    VariableValue variables;
    ValueTypeWrapper constants;
    // std::unordered_map<std::string, std::function<GameStateResponse(GameState)>> enforceRules; 
};












