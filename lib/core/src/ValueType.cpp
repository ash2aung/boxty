#include "ValueType.h"

ValueTypeWrapper &ValueTypeWrapper::operator[](int index)
{
    if (auto values = boost::variant2::get_if<std::vector<boost::recursive_wrapper<ValueTypeWrapper>>>(&value))
    {
        return (*values).at(index).get();
    }
    else
    {
        throw std::runtime_error("failed to get value from vector");
    }
}

ValueTypeWrapper &ValueTypeWrapper::operator[](std::string key)
{
    if (auto values = boost::variant2::get_if<std::unordered_map<std::string, boost::recursive_wrapper<ValueTypeWrapper>>>(&value))
        return (*values)[key].get();
    else
    {
        throw std::runtime_error("failed to get value from unordered map");
    }
}

ValueTypeWrapper::operator std::string()
{
    if (const std::string *val = boost::variant2::get_if<std::string>(&value))
    {
        return *val;
    }
    else
    {
        throw std::runtime_error("implicit conversion to std::string failed");
    }
}

ValueTypeWrapper::operator int()
{
    if (const int *val = boost::variant2::get_if<int>(&value))
    {
        return *val;
    }
    else
    {
        throw std::runtime_error("implicit conversion to int failed");
    }
}

ValueTypeWrapper::operator std::vector<boost::recursive_wrapper<ValueTypeWrapper>>(){
     if (const std::vector<boost::recursive_wrapper<ValueTypeWrapper>> *val = boost::variant2::get_if<std::vector<boost::recursive_wrapper<ValueTypeWrapper>>>(&value))
    {
        return *val;
    }
    else
    {
        throw std::runtime_error("implicit conversion to vector failed");
    }
}

ValueTypeWrapper &ValueTypeWrapper::operator=(ValueType other_value)
{
    value = other_value;
    return *this;
}

ValueTypeWrapper::ValueTypeWrapper(ValueType value_type)
{
    value = value_type;
}

// Old Implementation
bool OldValueType::compareValues(const Value& a, const Value& b) {
        if (a.index() == b.index()) {
            if (std::holds_alternative<int>(a)) {
                return std::get<int>(a) < std::get<int>(b);
            }
            if (std::holds_alternative<double>(a)) {
                return std::get<double>(a) < std::get<double>(b);
            }
            if (std::holds_alternative<std::string>(a)) {
                return std::get<std::string>(a) < std::get<std::string>(b);
            }
            if (std::holds_alternative<bool>(a)) {
                return std::get<bool>(a) < std::get<bool>(b);
            }
        }

        return a.index() < b.index();
    }

bool OldValueType::compareByKey(const Value& a, const Value& b, const std::string& key) {

    if (!std::holds_alternative<MapType>(a) || !std::holds_alternative<MapType>(b)) {
        throw std::runtime_error("Not a supported map type. Cannot sort by key.");
    }

    const auto& mapA = std::get<MapType>(a);
    const auto& mapB = std::get<MapType>(b);

    auto itA = mapA.find(key);
    auto itB = mapB.find(key);

    if (itA == mapA.end() || itB == mapB.end()) {
        throw std::runtime_error("Cannot find key in map(s)");
    }

    return std::visit([](auto&& valA, auto&& valB) {
        return OldValueType::compareValues(Value{valA}, Value{valB});
    }, itA->second, itB->second);
}

/*NOTE: Could not figure out how to get the below code to compile after updating the rest of the code, so it's commeted out*/
// // Return v as a string depending on what its original type is.
// std::string ListOperations::toString(const Value& v) {
//     return std::visit([](auto&& arg) -> std::string {
//         using T = std::decay_t<decltype(arg)>;

//         if constexpr (std::same_as<T, std::string>)
//             return arg;

//         else if constexpr (std::same_as<T, bool>)
//             return arg ? "true" : "false";

//         else if constexpr (std::same_as<T, std::map<std::string, NonMapValue>>) {
//             std::string s = "{";
//             for (auto&& [k, val] : arg) {
//                 std::string valStr = std::visit([](auto&& inner) -> std::string {
//                     using InnerT = std::decay_t<decltype(inner)>;
//                     if constexpr (std::same_as<InnerT, bool>)
//                         return inner ? "true" : "false";
//                     else if constexpr (std::same_as<InnerT, std::string>)
//                         return inner;
//                     else
//                         return std::to_string(inner);
//                 }, val);
//                 s += k + ":" + valStr + ",";
//             }
//             if (!arg.empty()) s.pop_back(); // remove trailing comma
//             s += "}";
//             return s;
//         }

//         else
//             return std::to_string(arg);
//     }, v);
// }

// // Get the value of a key
// std::string ListOperations::getKey(const Value& v, const std::string& key) {

//     if (auto p = std::get_if<MapType>(&v)) {
//         auto it = p->find(key);
//         if (it != p->end()) {
//             return std::visit([](auto&& val) -> std::string {
//                 using T = std::decay_t<decltype(val)>;
//                 if constexpr (std::is_same_v<T, std::string>)
//                     return val;
//                 else if constexpr (std::is_same_v<T, bool>)
//                     return val ? "true" : "false";
//                 else
//                     return std::to_string(val);
//             }, it->second);
//         }
//     }

//     // Fallback: return stringified version of the whole variant
//     return std::visit([](auto&& val) -> std::string {
//         using T = std::decay_t<decltype(val)>;
//         if constexpr (std::is_same_v<T, std::string>)
//             return val;
//         else if constexpr (std::is_same_v<T, bool>)
//             return val ? "true" : "false";
//         else
//             return std::to_string(Value{val});
//     }, v);
// }