#include "ValueType.h"
#include <spdlog/spdlog.h>

const ValueTypeWrapper& ValueTypeWrapper::operator[](const int index) const {
    if (!boost::variant2::holds_alternative<List>(value)) {
        throw std::runtime_error("ValueTypeWrapper: value is not a list");
    }

    auto& list = boost::variant2::get<List>(value);
    if (index < 0 || static_cast<size_t>(index) >= list.size()) {
        throw std::runtime_error("ValueTypeWrapper: index " + std::to_string(index) 
            + " out of range[0, " + std::to_string(list.size()) + "]");
    }

    return list[index].get();
}

ValueTypeWrapper& ValueTypeWrapper::operator[](const int index) {
    if (!boost::variant2::holds_alternative<List>(value)) {
        throw std::runtime_error("ValueTypeWrapper: value is not a list");
    }

    auto& list = boost::variant2::get<List>(value);
    if (index < 0 || static_cast<size_t>(index) >= list.size()) {
        throw std::runtime_error("ValueTypeWrapper: index " + std::to_string(index) 
            + " out of range[0, " + std::to_string(list.size()) + "]");
    }

    return list[index].get();
}

const ValueTypeWrapper& ValueTypeWrapper::operator[](const std::string& key) const {
    return at(key);
}

ValueTypeWrapper& ValueTypeWrapper::operator[](const std::string& key) {
    if (!boost::variant2::holds_alternative<Map>(value)) {
        throw std::runtime_error("ValueTypeWrapper: value is not a map");
    }

    auto& map = boost::variant2::get<Map>(value);

    return map[key].get();
}

const ValueTypeWrapper& ValueTypeWrapper::at(const std::string& key) const {
    if (!boost::variant2::holds_alternative<Map>(value)) {
        throw std::runtime_error("ValueTypeWrapper: value is not a map");
    }

    auto& map = boost::variant2::get<Map>(value);
    auto it = map.find(key);
    if (it == map.end()) {
        throw std::runtime_error("ValueTypeWrapper: Key " + key + " does not exist in map");
    }

    return it->second.get();    
}

ValueTypeWrapper::operator std::string() const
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
ValueTypeWrapper::operator std::string()
{
    if (std::string *val = boost::variant2::get_if<std::string>(&value))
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
        throw std::runtime_error("explicit conversion to int failed");
    }
}

ValueTypeWrapper::operator bool()
{
    if (const bool *val = boost::variant2::get_if<bool>(&value))
    {
        return *val;
    }
    else
    {
        throw std::runtime_error("explicit conversion to bool failed");
    }
}


ValueTypeWrapper::operator List() const{
     if (const List *val = boost::variant2::get_if<List>(&value))

    {
        return *val;
    }
    else
    {
        throw std::runtime_error("implicit conversion to vector failed");
    }
}
ValueTypeWrapper::operator List&(){
   if (auto *val = boost::variant2::get_if<List>(&value))
    {
        return *val;
    }
    else
    {
        throw std::runtime_error("implicit conversion to read-only map failed");
    }
}

ValueTypeWrapper::operator Map() const{
     if (const Map *val = boost::variant2::get_if<Map>(&value))

    {
        return *val;
    }
    else
    {
        throw std::runtime_error("implicit conversion to map failed");
    }
}

ValueTypeWrapper::operator const Map&() const{
   if (const Map *val = boost::variant2::get_if<Map>(&value))
    {
        return *val;
    }
    else
    {
        throw std::runtime_error("implicit conversion to read-only map failed");
    }
}

ValueTypeWrapper::operator Map&(){
   if (auto *val = boost::variant2::get_if<Map>(&value))
    {
        return *val;
    }
    else
    {
        throw std::runtime_error("implicit conversion to read-only map failed");
    }
}

ValueTypeWrapper &ValueTypeWrapper::operator=(ValueType other_value)
{
    value = std::move(other_value);
    return *this;
}

ValueTypeWrapper::ValueTypeWrapper(ValueType value_type)
{
    value = std::move(value_type);
}

bool ValueTypeWrapper::operator==(const ValueTypeWrapper& value) const {
    return equals(*this, value);
}

template <typename T>
T 
ValueTypeWrapper::getType() const {
    if (!boost::variant2::holds_alternative<T>(value)) {
        throw std::bad_cast();
    }
    return boost::variant2::get<T>(value);
}

// Helper methods

bool ValueTypeWrapper::isEmptyMap() const{
    if (const auto *val = boost::variant2::get_if<std::unordered_map<std::string, boost::recursive_wrapper<ValueTypeWrapper>>>(&value)){
        return val->empty();
    }
    return false;
}

bool ValueTypeWrapper::equals(const ValueTypeWrapper& a, const ValueTypeWrapper& b) {
    const auto& valueA = a.value;
    const auto& valueB = b.value;

    if (valueA.index() != valueB.index()) {
        spdlog::warn("ValueTypeWrapper::equals: values are not the same type");

        return false;
    }

    return boost::variant2::visit(Overload{
        [&](int valA) { 
            return valA == boost::variant2::get<int>(valueB); 
        },
        [&](double valA) { 
            return valA == boost::variant2::get<double>(valueB); 
        },
        [&](bool valA) { 
            return valA == boost::variant2::get<bool>(valueB); 
        },
        [&](const std::string& valA) { 
            return valA == boost::variant2::get<std::string>(valueB); 
        },
        [&](const List& listA) {
            const auto& listB = boost::variant2::get<List>(valueB);
            if (listA.size() != listB.size()) {
                return false;
            }
            for (const auto& [i, wrappedA] : listA | std::views::enumerate) {
                if (!equals(wrappedA.get(), listB[i].get())) {
                    return false;
                }
            }
            return true;
        },
        [&](const Map& mapA) {
            const auto& mapB = boost::variant2::get<Map>(valueB);
            if (mapA.size() != mapB.size()) {
                return false;
            }
            for (const auto& [key, valA] : mapA) {
                auto it = mapB.find(key);
                if (it == mapB.end() || !equals(valA.get(), it->second.get())) {
                    return false;
                }
            }
            return true;
        }
    }, valueA);
}

bool ValueTypeWrapper::lessThan(const ValueTypeWrapper& a, const ValueTypeWrapper& b) {
    const auto& valueA = a.value;
    const auto& valueB = b.value;

    if (valueA.index() != valueB.index()) {
        spdlog::warn("ValueTypeWrapper::lessThan: values are not the same type");

        return valueA.index() < valueB.index();
    }

    return boost::variant2::visit(Overload{
        [&](int valA) { 
            return valA < boost::variant2::get<int>(valueB); 
        },
        [&](double valA) { 
            return valA < boost::variant2::get<double>(valueB); 
        },
        [&](bool valA) { 
            return valA < boost::variant2::get<bool>(valueB); 
        },
        [&](const std::string& valA) { 
            return valA < boost::variant2::get<std::string>(valueB); 
        },
        [&](const List& listA) {
            const auto& listB = boost::variant2::get<List>(valueB);
            size_t compareLength = std::min(listA.size(), listB.size());

            for (const auto& [i, wrappedA] : listA | std::views::enumerate) {
                if (static_cast<size_t>(i) >= compareLength) {
                    break;
                }
                const auto& wrappedB = listB[i];
                
                if (lessThan(wrappedA.get(), wrappedB.get())) {
                    return true;
                }
                if (lessThan(wrappedB.get(), wrappedA.get())) {
                    return false;
                }
            }
            return listA.size() < listB.size();
        },
        [&](const Map& mapA) {
            const auto& mapB = boost::variant2::get<Map>(valueB);
            
            auto itA = mapA.begin();
            auto itB = mapB.begin();

            while (itA != mapA.end() && itB != mapB.end()) {
                if (itA->first != itB->first) {
                    return itA->first < itB->first;
                }
                
                if (lessThan(itA->second.get(), itB->second.get())) {
                    return true;
                }
                if (lessThan(itB->second.get(), itA->second.get())) {
                    return false;
                }

                ++itA;
                ++itB;
            }

            return mapA.size() < mapB.size();
        }
    }, valueA);
}

std::string ValueTypeWrapper::toString(const ValueTypeWrapper& value) {
    return boost::variant2::visit(Overload{
        [](int v) -> std::string { 
            return std::to_string(v); 
        },
        [](double v) -> std::string { 
            return std::to_string(v); 
        },
        [](bool v) -> std::string { 
            return v ? "true" : "false"; 
        },
        [](const std::string& v) -> std::string { 
            return v; 
        },
        [](const List& list) -> std::string {
            std::ostringstream oss;
            oss << "[";
            for (size_t i = 0; i < list.size(); ++i) {
                if (i > 0) oss << ", ";
                oss << toString(list[i].get());
            }
            oss << "]";
            return oss.str();
        },
        [](const Map& map) -> std::string {
            std::ostringstream oss;
            oss << "{";
            bool first = true;
            for (const auto& [key, val] : map) {
                if (!first) oss << ", ";
                first = false;
                oss << key << ": " << toString(val.get());
            }
            oss << "}";
            return oss.str();
        }
    }, value.value);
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