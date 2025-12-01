#pragma once
#include <algorithm>
#include <vector>
#include <string>
#include <unordered_map>
#include <map>
#include <variant>
#include <ranges>
#include <sstream>
#include <stdexcept>
#include <boost/variant2/variant.hpp>
#include <boost/variant/recursive_wrapper.hpp>

template<typename... Ts>
struct Overload : Ts... { 
    using Ts::operator()...; 
};

template<typename... Ts>
Overload(Ts...) -> Overload<Ts...>;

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

    ValueTypeWrapper& operator[](const std::string& key);

    const ValueTypeWrapper& operator[](const int index) const;
    ValueTypeWrapper& operator[](const int index);
    const ValueTypeWrapper& operator[](const std::string& key) const;
    const ValueTypeWrapper& at(const std::string& key) const;

    ValueTypeWrapper& operator=(ValueType other_value);

    explicit operator int();
    explicit operator bool();
    operator std::string();
    operator std::string() const;
    operator List() const;
    operator List&();
    operator Map() const;
    operator const Map&() const;
    operator Map&();
    bool operator==(const ValueTypeWrapper& value) const;

    ValueTypeWrapper() : value(std::string{}) {}
    ValueTypeWrapper(ValueType value);
    bool isEmptyMap() const;

    // Constructor overloads
    ValueTypeWrapper(int value) : value(value) {}
    ValueTypeWrapper(double value) : value(value) {}
    ValueTypeWrapper(bool value) : value(value) {}
    ValueTypeWrapper(const std::string& value) : value(value) {}
    ValueTypeWrapper(const char* value) : value(std::string(value)) {}

    template <typename T>
    T 
    getType() const {
        if (!boost::variant2::holds_alternative<T>(value)) {
            throw std::bad_cast();
        }
        return boost::variant2::get<T>(value);
    }

    // Helper methods
    static bool equals(const ValueTypeWrapper& a, const ValueTypeWrapper& b);
    static bool lessThan(const ValueTypeWrapper& a, const ValueTypeWrapper& b);
    static std::string toString(const ValueTypeWrapper& value);

};

// inline because method is not part of the class and will be defined in multiple files
 inline bool operator==(
    const boost::recursive_wrapper<ValueTypeWrapper>& lhs,
    const boost::recursive_wrapper<ValueTypeWrapper>& rhs
 ) {
    return lhs.get() == rhs.get();
 }

// Wraps a value. Mainly used for creating test data
// Ex. Wrap(1), Wrap("string"), Wrap(3.0)
template <typename T>
boost::recursive_wrapper<ValueTypeWrapper> Wrap(T&& value) {
    return boost::recursive_wrapper<ValueTypeWrapper>(ValueTypeWrapper(std::forward<T>(value)));
}

// Wraps multiple values into a list. Mainly used for creating test data
// Ex. WrapList("Alice", "Bob", "Charlie")
template <typename... Ts>
ValueTypeWrapper::List WrapList(Ts&&... values) {
    ValueTypeWrapper::List list;
    list.reserve(sizeof...(values));
    (list.emplace_back(ValueTypeWrapper(std::forward<Ts>(values))), ...);
    return list;
}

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