#pragma once
#include <variant>
#include "ControlStructureRules.hpp"
#include "IORules.hpp"
#include "ListOpsRules.hpp"

struct RuleStructure {
    using Variant = std::variant<
        std::monostate,
        ControlStructs::ForEach,
        ControlStructs::Match,
        ControlStructs::Loop,
        ControlStructs::ParallelForEach,
        MessageRule,
        InputChoiceRule,
        InputTextRule,
        InputRangeRule,
        InputVoteRule,
        Extend,
        Discard
    >; //to be visited by RuleExecuter

    Variant data;
};