#include "InputText.h"
#include <sstream>
#include <algorithm>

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

bool InputText::receiveResponse(const std::string &response){
    // if player responded but sent empty space-only text
    // I am not sure what else can we check, because it is free text i guess
    const bool isBlank = std::all_of(response.begin(), response.end(), ::isspace);
    if (response.empty() || isBlank) {
        response_ = std::nullopt;
        return false;
    }
    response_ = response;
    return true;
}

std::optional<std::string> InputText::getResponse() const
{
    return response_;
}