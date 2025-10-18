#include "ListOps.h"

void ListOperations::extend(List& list, const List& expression) {
    list.insert(list.end(), expression.begin(), expression.end());
}

void ListOperations::reverse(List& list) {
    std::ranges::reverse(list);
}

void ListOperations::shuffle(List& list, std::optional<unsigned> seed) {
    std::mt19937 rng;
    if (seed.has_value()) {
        rng.seed(seed.value());  
    }
    else {
        std::random_device rd;
        rng.seed(rd());
    }
    
    std::ranges::shuffle(list, rng);
}

void ListOperations::sort(List& list, std::optional<std::string> key) {
    if (!key) {
        std::ranges::sort(list, [](const Value& a, const Value& b) {
            return compareValues(a, b);
        });
    } else {
        std::ranges::sort(list, [&](const Value& a, const Value& b) {
            return compareByKey(a, b, *key);
        });
    }
}

void ListOperations::deal(std::map<std::string, List>& lists,
                          int count,
                          const std::vector<std::string>& players,
                          const List& expression) {
    if (players.empty() || expression.empty()) return;
    if (count < 0) throw std::invalid_argument("Cannot deal a negative amount of elements");

    const std::size_t totalToDeal =
        std::min<std::size_t>(static_cast<std::size_t>(count) * players.size(), expression.size());

    for (std::size_t i = 0; i < totalToDeal; ++i) {
        const auto& item   = expression[i];
        const auto& player = players[i % players.size()];
        lists[player].push_back(item);
    }
}

// Discards from the beginning/top of the list
void ListOperations::discard(int count, List& list) {
    if (count < 0) {
        throw std::invalid_argument("Cannot discard a negative amount");
    }
    
    const auto toRemove = std::min(static_cast<size_t>(count), list.size());

    list.erase(list.begin(), list.begin() + toRemove);
}

bool ListOperations::compareValues(const Value& a, const Value& b) {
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

bool ListOperations::compareByKey(const Value& a, const Value& b, const std::string& key) {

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
        return compareValues(Value{valA}, Value{valB});
    }, itA->second, itB->second);
}

/*NOTE: Could not figure out how to get the below code to compile after updating the rest of the code, so it's commeted out*/
// void ListOperations::printList(const List& list) {
//     std::cout << "[ ";
//     for (const auto& v : list) {
//         std::cout << toString(v) << " ";
//     }
//     std::cout << "]\n";
// }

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