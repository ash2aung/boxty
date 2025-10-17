#pragma once
#include <algorithm>
#include <iostream>
#include <map>
#include <optional>
#include <random>
#include <ranges>
#include <string>
#include <unordered_map>
#include <variant>
#include <vector>

class ListOperations {
public:
    // What Value can be is subject to change. The list of types may be inaccurate
    using Value = std::variant<int, double, std::string,
                               std::map<std::string, std::string>>;
    using List = std::vector<Value>;

    // Might make this a reference depending on how it interacts with GameEngine. Or change implementation to not require storing lists.
    std::unordered_map<std::string, List> lists;

    // Main operations
    void extend(const std::string& listName, const List& expression);
    void reverse(const std::string& listName);
    void shuffle(const std::string& listName);
    void sort(const std::string& listName, std::optional<std::string> key = std::nullopt);
    void deal(int count, const std::vector<std::string>& players, const List& expression);
    void discard(int count, const std::string& listName);

    // For debugging
    void printList(const std::string& listName) const;

private:
    std::mt19937 rng{std::random_device{}()};

    static std::string toString(const Value& v);
    static std::string getKey(const Value& v, const std::string& key);
};
