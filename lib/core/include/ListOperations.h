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

class ListOperations {
public:

    using NonMapValue = std::variant<
        int, 
        double,
        bool, 
        std::string
    >;
    using MapType = std::map<std::string, NonMapValue>;

    // What Value can be is subject to change. The list of types may be inaccurate
    using Value = std::variant<
        int, 
        double, 
        bool,
        std::string,
        MapType
    >;
    using List = std::vector<Value>;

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

private:
    static bool compareValues(const Value& a, const Value& b);
    static bool compareByKey(const Value& a, const Value& b, const std::string& key);
    static std::string toString(const Value& v);
    static std::string getKey(const Value& v, const std::string& key);
};
