#include "InputChoice.h"
#include <sstream>
#include <format>


InputChoice::InputChoice(const InputData& data, std::vector<std::string> choices)
    : choices_(std::move(choices)) {
    data_ = data;
}

std::string InputChoice::requestInput() const {
    std::ostringstream out;
    out << "input choice to " << data_.playerId << " {\n";
    out << "  prompt: \"" << data_.prompt << "\"\n";
    out << "  choices: ";
    for (size_t i = 0; i < choices_.size(); ++i) {
        out << choices_[i];
        if (i < choices_.size() - 1)
            out << ", ";
    }
    out << "\n  target: " << data_.target << "\n";
    if (data_.timeout)
        out << "  timeout: " << *data_.timeout << "\n";
    out << "}";
    return out.str();
}


bool InputChoice::receiveResponse(const std::string& response) {
   const bool valid = (std::ranges::find(choices_, response) != choices_.end());
    if (valid) {
        response_ = response;
        return true;
    } else {
        response_ = std::nullopt;
        return false;
    }
}


std::optional<std::string> InputChoice::getResponse() const {
    return response_;
}