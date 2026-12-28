// What an owner fills in or uploads for a setting. The first byte picks the kind of setting, and '8'
// reads the rest as the server's own settings file.
#include <fstream>
#include <unistd.h>
#include "FuzzServer.h"
#include "GameSpecification.h"
#include "Protocol.h"
#include "ServerConfig.h"

namespace {

// The value that the rules see should be the one in the file
bool isSame(const nlohmann::json& json, const ValueTypeWrapper& value) {
    if (json.is_array()) {
        const auto* list = value.items();
        return list && list->size() == json.size() &&
            std::equal(json.begin(), json.end(), list->begin(), [](const auto& j, const auto& v) { return isSame(j, v.get()); });
    }
    if (json.is_object()) {
        const auto* map = value.fields();
        return map && map->size() == json.size() && std::all_of(json.items().begin(), json.items().end(), [&](const auto& item) {
            const auto it = map->find(item.key());
            return it != map->end() && isSame(item.value(), it->second.get());
        });
    }
    if (json.is_number()) return ValueTypeWrapper::equals(value, ValueTypeWrapper(json.get<double>()));
    if (json.is_boolean()) return ValueTypeWrapper::equals(value, ValueTypeWrapper(json.get<bool>()));
    return json.is_string() && ValueTypeWrapper::equals(value, ValueTypeWrapper(json.get<std::string>()));
}

void readServerFile(const std::string& text) {
    static const auto file = std::filesystem::temp_directory_path() / ("boxty_fuzz_" + std::to_string(::getpid()) + ".json");
    std::ofstream(file, std::ios::binary) << text;
    try {
        const auto config = readServerConfig(file);
        require(config.port != 0, "the server got port 0");
    } catch (const std::runtime_error&) {
    }
    std::filesystem::remove(file);
}

std::vector<ConfigVariant> settings() {
    IntegerConfig ranged;
    ranged.rangeMin = 1;
    ranged.rangeMax = 9;
    ranged.defaultValue = 3;
    EnumConfig choice;
    choice.choices = {{"easy", "Slow"}, {"hard", "Quick"}};
    choice.choiceOrder = {"easy", "hard"};
    return {IntegerConfig{}, ranged, BooleanConfig{}, StringConfig{}, choice, QuestionAnswerConfig{}, MultipleChoiceConfig{}, JsonConfig{}};
}

} // namespace

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
    static const auto kinds = settings();
    if (size == 0) return 0;
    const std::string text(reinterpret_cast<const char*>(data) + 1, size - 1);
    if (data[0] == '8') { readServerFile(text); return 0; }

    const auto& setting = kinds[data[0] % kinds.size()];
    ValueTypeWrapper value;
    try {
        value = settingFromText(setting, text);
    } catch (const std::runtime_error&) {
        return 0;
    }
    ValueTypeWrapper::toDisplay(value);
    const bool isUpload = std::holds_alternative<QuestionAnswerConfig>(setting) ||
        std::holds_alternative<MultipleChoiceConfig>(setting) || std::holds_alternative<JsonConfig>(setting);
    if (isUpload) require(isSame(nlohmann::json::parse(text), value), "an upload changed while it was read");
    return 0;
}
