#include "ListOps.h"

using Value = ValueType::Value;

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
            return ValueType::compareValues(a, b);
        });
    } else {
        std::ranges::sort(list, [&](const Value& a, const Value& b) {
            return ValueType::compareByKey(a, b, *key);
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

/*NOTE: Could not figure out how to get the below code to compile after updating the rest of the code, so it's commeted out*/
// void ListOperations::printList(const List& list) {
//     std::cout << "[ ";
//     for (const auto& v : list) {
//         std::cout << toString(v) << " ";
//     }
//     std::cout << "]\n";
// }