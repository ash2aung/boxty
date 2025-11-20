#pragma once
#include <algorithm>
#include <functional>
#include <iostream>
#include <map>
#include <optional>
#include <random>
#include <ranges>
#include <string>
#include <vector>
#include "ValueType.h"

using List = ValueTypeWrapper::List;
using Map = ValueTypeWrapper::Map;

class ListOperations {
public:
    // Main operations
    static void extend(List& list, const List& expression);
    static void reverse(List& list);
    static void shuffle(List& list, std::optional<unsigned> seed = std::nullopt);
    static void sort(List& list, std::optional<std::string> key = std::nullopt);
    // TODO: Still not sure if I want deal to be void or return something.
    static void deal(std::map<std::string, List>& lists, size_t count, const std::vector<std::string>& players, const List& expression);
    static void discard(size_t count, List& list);

    // List Attributes
    static size_t size(const List& list);
    static List elements(const List& list);
    static List elementsByKey(const List& list, const std::string& key);
    static bool contains(const List& list, const ValueTypeWrapper& value);
    static List collect(const List& list, const std::function<bool(const ValueTypeWrapper&)>& predicate);

    // For debugging
    static void printList(const List& list);
};