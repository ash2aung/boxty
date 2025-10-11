#include "ListOps.h"

void ListOperations::extend(const std::string& listName, const List& expression) {
    auto& list = lists[listName];
    list.insert(list.end(), expression.begin(), expression.end());
}

void ListOperations::reverse(const std::string& listName) {
    auto& list = lists[listName];
    std::ranges::reverse(list);
}

void ListOperations::shuffle(const std::string& listName) {
    auto& list = lists[listName];
    std::ranges::shuffle(list, rng);
}

void ListOperations::sort(const std::string& listName, std::optional<std::string> key) {
    auto& list = lists[listName];

    if (!key) {
        std::ranges::sort(list, [](const Value& a, const Value& b) {
            return toString(a) < toString(b);
        });
    } else {
        std::ranges::sort(list, [&](const Value& a, const Value& b) {
            auto ka = getKey(a, *key);
            auto kb = getKey(b, *key);
            return ka < kb;
        });
    }
}

void ListOperations::deal(int count, const std::vector<std::string>& players, const List& expression) {
    if (players.empty() || expression.empty() || count <= 0)
        return;

    // TODO: Replace this with something easier to read. Was trying to avoid a raw loop but this may be worse
    auto limited = expression | std::views::take(count);
    int index = 0;
    for (auto&& card : limited) {
        const auto& player = players[index++ % players.size()];
        lists[player].push_back(card);
    }
}

// Discards from the beginning/top of the list
void ListOperations::discard(int count, const std::string& listName) {
    auto& list = lists[listName];
    if (count >= static_cast<int>(list.size())) {
        list.clear();
    } else {
        list.erase(list.begin(), list.begin() + count);
    }
}

void ListOperations::printList(const std::string& listName) const {
    if (!lists.contains(listName)) {
        std::cout << listName << " not found.\n";
        return;
    }
    std::cout << listName << " = [ ";
    for (const auto& v : lists.at(listName)) {
        std::cout << toString(v) << " ";
    }
    std::cout << "]\n";
}

// Return v as a string depending on what its original type is.
std::string ListOperations::toString(const Value& v) {
    return std::visit([](auto&& arg) -> std::string {
        using T = std::decay_t<decltype(arg)>; // check what data type v is
        if constexpr (std::same_as<T, std::string>)
            return arg;
        else if constexpr (std::same_as<T, std::map<std::string, std::string>>) {
            std::string s = "{";
            for (auto&& [k, val] : arg)
                s += k + ":" + val + ",";
            s += "}";
            return s;
        } else
            return std::to_string(arg);
    }, v);
}

// Get the value of a key
std::string ListOperations::getKey(const Value& v, const std::string& key) {
    if (auto p = std::get_if<std::map<std::string, std::string>>(&v)) {
        if (p->contains(key)) return p->at(key);
    }
    return toString(v);
}