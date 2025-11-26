#pragma once
#include <variant>
#include "ControlStructures.h"

struct RuleStructure {
    using Variant = std::variant<
        std::monostate,
        ControlStructs::ForEach,
        ControlStructs::Match,
        ControlStructs::Loop,
        ControlStructs::ParallelForEach
    >; //to be visited by RuleExecuter

    Variant data;
};