// A game in JSON: read it, check it, and play it
#include "JsonSpecification.h"
#include "PlayGame.h"

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
    const std::string text(reinterpret_cast<const char*>(data), size);
    GameSpecification spec;
    try {
        spec = readJsonSpecification(text);
        checkSpecification(spec);
    } catch (const std::runtime_error& problem) {
        show("Skipped:", problem.what());
        return 0;
    } catch (const nlohmann::json::exception&) {
        return 0; // not JSON at all
    }
    playGame(std::move(spec), text);
    return 0;
}
