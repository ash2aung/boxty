#include "GameEngine.h"

GameEngine::GameEngine(std::vector<Rule> rules)
    : rules_(std::move(rules)) {}

std::unique_ptr<HumanInput> GameEngine::createInputFromRule(const Rule& rule) {
        InputData data{
        rule.playerId,
        rule.prompt,
        rule.target,
        rule.timeout
    };

    switch (rule.type) {
        case Rule::Type::InputChoice:
            return std::make_unique<InputChoice>(data, rule.choices);
        case Rule::Type::InputVote:
            return std::make_unique<InputVote>(data, rule.choices);
        case Rule::Type::InputRange:
            return std::make_unique<InputRange>(data, rule.min, rule.max);
        case Rule::Type::InputText:
            return std::make_unique<InputText>(data);
        default:
            return nullptr;
    }
}

void GameEngine::processRules() {
    for (const auto& rule : rules_) {
        auto input = createInputFromRule(rule);
        if (!input) continue; // skip non-input rules

        // In the real system, this would go to GameEngineManager
        std::string msg = input->requestInput();
        std::cout << msg << "\n\n";

        //maybe ask GameEngineManager or lobby for response 
        bool accepted = input->receiveResponse("example-response");
        if (accepted){
            auto resp = input->getResponse();
            if (resp && !resp->empty()){
                std::cout << "Player responded: " << *resp << "\n";
            }else{
                std::cout << "Player did not respond.\n";
            }
        } else{
            std::cout << "Invalid response from player.\n";
        }
    }
}