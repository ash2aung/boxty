/*NOTICE: All CREDIT GOES TO FIONA - fca*/
#pragma once
#include <vector>
#include <string>
#include <map>
#include <variant>
#include <stdexcept>

struct ValueType {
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

    // Helper functions
    static bool compareValues(const Value& a, const Value& b);
    static bool compareByKey(const Value& a, const Value& b, const std::string& key);
    static std::string toString(const Value& v);
    static std::string getKey(const Value& v, const std::string& key);
};