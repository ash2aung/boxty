#pragma once
#include <variant>
#include "AssignmentRule.hpp"
#include "ControlStructureRules.hpp"
#include "IORules.hpp"
#include "ListOpsRules.hpp"
#include "ScoreRules.hpp"

struct RuleStructure {
    using Variant = std::variant<
        std::monostate,
        ControlStructs::Block,
        ControlStructs::ForEach,
        ControlStructs::Match,
        ControlStructs::Loop,
        ControlStructs::ParallelForEach,
        ControlStructs::InParallel,
        ControlStructs::Timed,
        MessageRule,
        Scores,
        InputChoiceRule,
        InputTextRule,
        InputRangeRule,
        InputVoteRule,
        Extend,
        Reverse,
        Shuffle,
        Sort,
        Deal,
        Discard,
        AssignmentRule
    >; //to be visited by RuleExecuter

    Variant data;
};
