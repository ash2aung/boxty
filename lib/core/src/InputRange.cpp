#include "InputRange.h"
#include <sstream>

InputRange::InputRange(const InputData& data, int minVal, int maxVal)
    : minVal_(minVal), maxVal_(maxVal) {
    data_ = data;
}

std::string InputRange::requestInput() const {
    std::ostringstream out;
    out << "input range to " << data_.playerId << " {\n";
    out << "  prompt: \"" << data_.prompt << "\"\n";
    out << "  range: (" << minVal_ << ", " << maxVal_ << ")\n";
    out << "  target: " << data_.target << "\n";
    if (data_.timeout) out << "  timeout: " << *data_.timeout << "\n";
    out << "}";
    return out.str();
}

void InputRange::receiveResponse(const std::string& response) {
    response_ = response;
}

std::optional<std::string> InputRange::getResponse() const {
    return response_;
}