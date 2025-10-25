#pragma once
#include "HumanInput.h"
#include <vector>

class InputVote : public HumanInput {
public:
    InputVote(const InputData& data, std::vector<std::string> choices);

    std::string requestInput() const override;
    bool receiveResponse(const std::string& response) override;
    std::optional<std::string> getResponse() const override;

private:
    std::vector<std::string> choices_;
   std::optional<std::string> response_;
};