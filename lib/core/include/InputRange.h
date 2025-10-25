#pragma once
#include "HumanInput.h"

class InputRange : public HumanInput {
public:
    InputRange(const InputData& data, int minVal, int maxVal);

    std::string requestInput() const override;
    bool receiveResponse(const std::string& response) override;
    std::optional<std::string> getResponse() const override;

private:
    int minVal_;
    int maxVal_;
   std::optional<std::string> response_;
};