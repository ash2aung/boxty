#pragma once
#include "HumanInput.h"

class InputText : public HumanInput {
public:
    explicit InputText(const InputData& data);

    std::string requestInput() const override;
    void receiveResponse(const std::string& response) override;
    std::optional<std::string> getResponse() const override;

private:
    std::optional<std::string> response_;
};