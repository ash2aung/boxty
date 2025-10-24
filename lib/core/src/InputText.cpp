#include "InputText.h"
#include <sstream>

InputText::InputText(const InputData &data)
{
    data_ = data;
}

std::string InputText::requestInput() const
{
    std::ostringstream out;
    out << "input text to " << data_.playerId << " {\n";
    out << "  prompt: \"" << data_.prompt << "\"\n";
    out << "  target: " << data_.target << "\n";
    if (data_.timeout)
        out << "  timeout: " << *data_.timeout << "\n";
    out << "}";
    return out.str();
}

void InputText::receiveResponse(const std::string &response)
{
    response_ = response;
}

std::optional<std::string> InputText::getResponse() const
{
    return response_;
}