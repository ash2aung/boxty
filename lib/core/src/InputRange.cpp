#include "InputRange.h"
#include <sstream>
#include <algorithm>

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

bool InputRange::receiveResponse(const std::string& response) {
    try {
        int value = std::stoi(response);
        if (value >= minVal_ && value <= maxVal_) {
            response_ = response;
            return true;
        }
        // value is numeric but outside range
        response_ = std::nullopt;
        return false;
    }
    catch(...){
        // if non numeric or anything else
        response_ = std::nullopt;
        return false; 
    }
}
    
std::optional<std::string> InputRange::getResponse() const {
    return response_;
}