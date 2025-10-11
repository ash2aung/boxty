#include <variant>
#include <unordered_map>
#include <vector>
#include <functional>
#include <string>
#include <vector>
#include <memory> 
#include <functional>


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


struct ConstantValue;
using ConstantValueType = std::variant<
      int,
      double,
      bool,
      std::string,
      std::shared_ptr<ConstantValue>,
      std::vector<std::string>,
      std::vector<std::shared_ptr<ConstantValue>>,             
      std::unordered_map<std::string, std::shared_ptr<ConstantValue>>,
      std::unordered_map<std::string, std::string>
  >; 

struct ConstantValue {
    std::unordered_map<std::string, ConstantValueType> value;
};

struct GameStateResponse{
    std::string state_res;
};

struct GameState{
    std::string state;
};

struct GameSpecification{
    GameSpecification();
    std::string name; 
    std:: pair<int, int> num_rounds;
    std::pair<int, int> player_range;
    bool audience;
    bool public_voting;
    VariableValue variables;
    ConstantValue constants;
    std::unordered_map<std::string, std::function<GameStateResponse(GameState)>> enforceRules; 
};












