// A .game file: read it, check it, and play it
#include "PlayGame.h"
#include "TreeInterpreter.h"

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
    const std::string text(reinterpret_cast<const char*>(data), size);
    GameSpecification spec;
    try {
        spec = TreeInterpreter{}.readSpecification(text);
        checkSpecification(spec);
    } catch (const std::runtime_error& problem) {
        show("Skipped:", problem.what());
        return 0; // a game with a mistake in it, which the server skips
    }
    playGame(std::move(spec), text);
    return 0;
}
