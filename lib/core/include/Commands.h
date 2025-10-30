#pragma once

#include "CommandRouter.h"

// This file doesn’t declare individual commands,
// it just ensures the Commands.cpp file is included
// and linked during compilation.
//
// Usage:
//   #include "Commands.h"  (in IOManager.cpp or main.cpp)
//
// It will pull in all REGISTER_COMMAND(...) entries
// from Commands.cpp at link time.

void RegisterAllCommands(CommandRouter& router);
