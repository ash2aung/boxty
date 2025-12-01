#pragma once

#include <optional>
#include <string>

struct Player { int wins = 0; std::optional<std::string> choice; };
    // Put out of the private section as so it can be accessed by GameState so 
    // ControlStructures can use it. Kept it out of GameEngine to deal with circular dependency
