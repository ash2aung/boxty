#pragma once
#include <vector>
#include <string>
#include <unordered_map>
#include <map>
#include <variant>
#include <stdexcept>
#include <boost/variant2/variant.hpp>
#include <boost/variant/recursive_wrapper.hpp>

//struct Value;
struct ValueTypeWrapper;

using ValueList = std::vector<boost::recursive_wrapper<ValueTypeWrapper>>;
using ValueMap = std::unordered_map<std::string, boost::recursive_wrapper<ValueTypeWrapper>>;

using ValueType = boost::variant2::variant<
    int,
    double,
    bool,
    std::string,
    ValueList,
    ValueMap
>;

struct ValueTypeWrapper{
    using List = ValueList;
    using Map = ValueMap;

    ValueType value;
    ValueTypeWrapper& operator[](int index);
    ValueTypeWrapper& operator[](std::string key);
    ValueTypeWrapper& operator=(ValueType other_value);
    operator std::string();
    operator std::vector<boost::recursive_wrapper<ValueTypeWrapper>>();
    ValueTypeWrapper() : value(std::string{}) {}
    ValueTypeWrapper(ValueType value);
    ValueTypeWrapper(const ValueTypeWrapper& other) = default;
    ValueTypeWrapper(ValueTypeWrapper&& other) noexcept = default;
    ValueTypeWrapper& operator=(const ValueTypeWrapper& other) = default;
    ValueTypeWrapper& operator=(ValueTypeWrapper&& other) noexcept = default;
    
};



struct OldValueType {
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