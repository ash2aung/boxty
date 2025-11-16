#include "ListOps.h"
#include <spdlog/spdlog.h>

using Value = OldValueType::Value;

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
            return OldValueType::compareValues(a, b);
        });
    } else {
        std::ranges::sort(list, [&](const Value& a, const Value& b) {
            return OldValueType::compareByKey(a, b, *key);
        });
    }
}

void ListOperations::deal(std::map<std::string, List>& lists, int count, const std::vector<std::string>& players, const List& expression) {
    if (players.empty() || expression.empty())
        return;

    if (count < 0) {
        throw std::invalid_argument("Cannot deal a negative amount of elements");
    }

    size_t totalToDeal = std::min(count * players.size(), expression.size());
    
    for (auto [i, item] : expression | std::views::take(totalToDeal) | std::views::enumerate) {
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

// List Attributes //
size_t ListOperations::size(const List& list) {
    return list.size();
}

// TODO: I don't think elements HAVE to be maps, so I will need to update this to handle both
List ListOperations::elements(const List& list) {
    List result;

    for (const auto& element : list) {
        if (std::holds_alternative<OldValueType::MapType>(element)) {
            result.push_back(element);
        } else {
            spdlog::debug("ListOperations::elements(): element is not a map, excluding it from result");
        }
    }

    return result;
}

List ListOperations::elementsByKey(const List& list, const std::string& key) {
    List result;

    for (const auto& element : list) {
        if (std::holds_alternative<OldValueType::MapType>(element)) {
            const auto& map = std::get<OldValueType::MapType>(element);
            auto it = map.find(key);

            if (it != map.end()) {
                result.push_back(std::visit([] (auto&& inner) -> OldValueType::Value {
                    return inner;
                }, it->second));
            } else {
                spdlog::warn("ListOperations::elementsByKey(): Key '{}' not found in element", key);
            }

        } else {
            spdlog::debug("ListOperations::elementsByKey(): element is not a map, excluding it from result");
        }
    }

    return result;
}

bool ListOperations::contains(const List& list, const OldValueType::Value& value) {
    return std::ranges::any_of(list, [&](const auto& element) {
        if (!OldValueType::compareValues(element, value) && !OldValueType::compareValues(value, element)) {
            return true;
        }

        //TODO: Need to figure out of contains should be able to handle maps
        if (std::holds_alternative<OldValueType::MapType>(element)) {
            const auto& map = std::get<OldValueType::MapType>(element);

            for (const auto& [key, val] : map) {
                OldValueType::Value wrappedVal = std::visit([] (auto&& inner) -> OldValueType::Value {
                    return inner;
                }, val);

                if (!OldValueType::compareValues(wrappedVal, value) && !OldValueType::compareValues(value, wrappedVal)) {
                    return true;
                }
            }
        }

        return false;
    });
}

List ListOperations::collect(const List& list, const std::function<bool(const OldValueType::Value&)>& predicate) {
    List result;
    
    // TODO: Decide if this should return entire list or an empty one
    if (!predicate) {
        spdlog::warn("ListOperations::collect(): No predicate function, returning entire list.");
        return list;
    }

    // TODO: Look to see if there's an algorithm that can replace this loop
    for (const auto& element : list) {
        if (predicate(element)) {
            result.push_back(element);
        } 
    }

    return result;
}

/*NOTE: Could not figure out how to get the below code to compile after updating the rest of the code, so it's commented out*/
// void ListOperations::printList(const List& list) {
//     std::cout << "[ ";
//     for (const auto& v : list) {
//         std::cout << toString(v) << " ";
//     }
//     std::cout << "]\n";
// }