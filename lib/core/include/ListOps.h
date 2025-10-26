#pragma once
#include <algorithm>
#include <iostream>
#include <map>
#include <optional>
#include <random>
#include <ranges>
#include <string>
#include <variant>
#include <vector>
#include "ValueType.h"

using List = ValueType::List;
class ListOperations {
public:
    // Main operations
    static void extend(List& list, const List& expression);
    static void reverse(List& list);
    static void shuffle(List& list, std::optional<unsigned> seed = std::nullopt);
    static void sort(List& list, std::optional<std::string> key = std::nullopt);
    // TODO: Still not sure if I want deal to be void or return something.
    static void deal(std::map<std::string, List>& lists, int count, const std::vector<std::string>& players, const List& expression);
    static void discard(int count, List& list);

    // For debugging
    static void printList(const List& list);
};