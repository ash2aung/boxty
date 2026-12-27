#pragma once
#include <string>
#include <vector>

// scores ["wins", "health"]
// Shows a scoreboard on the main screen, sorted by the first attribute.
struct Scores {
    std::vector<std::string> keys;
    bool ascending = false;
};
