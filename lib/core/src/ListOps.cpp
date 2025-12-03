#include "ListOps.h"
#include <spdlog/spdlog.h>

using Value = ValueType;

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
        std::ranges::sort(list, [](const auto& a, const auto& b) {
            return ValueTypeWrapper::lessThan(a.get(), b.get());
        });
    } else {
        std::ranges::sort(list, [&](const auto& a, const auto& b) {
            const auto& valueA = a.get().value;
            const auto& valueB = b.get().value;

            if (!boost::variant2::holds_alternative<Map>(valueA) || !boost::variant2::holds_alternative<Map>(valueB)) {
                throw std::runtime_error("Not a supported map type. Cannot sort by key.");
            }

            const auto& mapA = boost::variant2::get<Map>(valueA);
            const auto& mapB = boost::variant2::get<Map>(valueB);

            auto itA = mapA.find(*key);
            auto itB = mapB.find(*key);

            if(itA == mapA.end() || itB == mapB.end()) {
                throw std::runtime_error("Key does not exist in map(s). Cannot sort by key.");
            }

            const ValueTypeWrapper& keyA = itA->second.get();
            const ValueTypeWrapper& keyB = itB->second.get();

            return ValueTypeWrapper::lessThan(keyA, keyB);
        });
    }
}

void ListOperations::deal(std::map<std::string, List>& lists, int count, const std::vector<std::string>& players, const List& expression) {
    if (players.empty() || expression.empty()) {
        spdlog::warn("ListOperations::deal(): player list or expression empty, dealing nothing.");
        return;
    }

    if (count < 0) {
        throw std::invalid_argument("Cannot deal a negative amount of elements");
    }

    if (count == 0) {
        spdlog::warn("ListOperations::deal(): count is 0, dealing nothing.");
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

    if (count == 0) {
        // spdlog::warn("ListOperations::discard(): count is 0, discarding nothing.");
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
        if (boost::variant2::holds_alternative<Map>(element.get().value)) {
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
        if (boost::variant2::holds_alternative<Map>(element.get().value)) {
            const auto& map = boost::variant2::get<Map>(element.get().value);
            auto it = map.find(key);

            if (it != map.end()) {
                result.push_back(it->second);
            } else {
                spdlog::warn("ListOperations::elementsByKey(): Key '{}' not found in element", key);
            }

        } else {
            spdlog::debug("ListOperations::elementsByKey(): element is not a map, excluding it from result");
        }
    }

    return result;
}

bool ListOperations::contains(const List& list, const ValueTypeWrapper& value) {
    return std::ranges::any_of(list, [&](const auto& element) {
        const auto& inner = element.get();

        if (ValueTypeWrapper::equals(inner, value)) {
            return true;
        }

        //TODO: Need to figure out of contains should be able to handle maps
        if (boost::variant2::holds_alternative<Map>(inner.value)) {
            const auto& map = boost::variant2::get<Map>(inner.value);

            return std::ranges::any_of(map, [&](const auto& kv) {
                return ValueTypeWrapper::equals(kv.second.get(), value);
            });
        }

        return false;
    });
}

List ListOperations::collect(const List& list, const std::function<bool(const ValueTypeWrapper&)>& predicate) {
    List result;
    
    // TODO: Decide if this should return entire list or an empty one
    if (!predicate) {
        spdlog::warn("ListOperations::collect(): No predicate function, returning empty list.");
        return result;
    }

    std::ranges::copy_if(list, std::back_inserter(result), [&](const auto& element) {
        return predicate(element.get());
    });

    return result;
}

void ListOperations::printList(const List& list) {
    std::ostringstream oss;
    oss << "[";
    for (const auto& v : list) {
        oss << ValueTypeWrapper::toString(v.get()) << " ";
    }
    oss << "]\n";

    spdlog::info("{}", oss.str());
}