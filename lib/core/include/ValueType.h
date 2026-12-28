#pragma once
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>
#include <typeinfo>
#include <unordered_map>
#include <utility>
#include <vector>
#include <boost/variant2/variant.hpp>
#include <boost/variant/recursive_wrapper.hpp>

template<typename... Ts>
struct Overload : Ts... {
    using Ts::operator()...;
};

template<typename... Ts>
Overload(Ts...) -> Overload<Ts...>;

struct ValueTypeWrapper;

using ValueList = std::vector<boost::recursive_wrapper<ValueTypeWrapper>>;
using ValueMap = std::unordered_map<std::string, boost::recursive_wrapper<ValueTypeWrapper>>;

// A player or an audience member. Every other value is copied when it is stored somewhere new,
// but a person is shared: `winners` and `players` hold the same people, so
// `winner.wins <- winner.wins + 1` changes the player's own score.
struct PersonRef {
    std::shared_ptr<ValueMap> fields;
};

using ValueType = boost::variant2::variant<
    int,
    double,
    bool,
    std::string,
    ValueList,
    ValueMap,
    PersonRef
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

    // The fields of a map or a person, or nullptr for any other value.
    Map* fields();
    const Map* fields() const;
    // The items of a list, or nullptr for any other value.
    List* items();
    const List* items() const;
    bool isPerson() const;

    // Helper methods
    static bool equals(const ValueTypeWrapper& a, const ValueTypeWrapper& b);
    static bool lessThan(const ValueTypeWrapper& a, const ValueTypeWrapper& b);
    static std::string toString(const ValueTypeWrapper& value);
    // How a value reads inside a message: lists are joined with commas, and people and named
    // things are shown by their name.
    static std::string toDisplay(const ValueTypeWrapper& value);
    // What the value is, for error messages: "a list", "a number"...
    static std::string kindOf(const ValueTypeWrapper& value);
    // Throws std::runtime_error when a value is larger, or has more lists inside each other, than any
    // game needs. A loop can double a list on every pass, which soon takes all the memory there is.
    static void checkSize(const ValueTypeWrapper& value);
    static void checkSize(const List& list);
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
