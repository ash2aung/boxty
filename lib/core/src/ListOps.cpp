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

void ListOperations::deal(int count, const std::vector<std::string>& playerLists, const List& fromExpr) {
    if (playerLists.empty() || fromExpr.empty() || count <= 0)
        return;

    // TODO: Replace this with something easier to read
    auto limited = fromExpr | std::views::take(count);
    int index = 0;
    for (auto&& card : limited) {
        const auto& player = playerLists[index++ % playerLists.size()];
        lists[player].push_back(card);
    }
}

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

std::string ListOperations::toString(const Value& v) {
    return std::visit([](auto&& arg) -> std::string {
        using T = std::decay_t<decltype(arg)>;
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

std::string ListOperations::getKey(const Value& v, const std::string& key) {
    if (auto p = std::get_if<std::map<std::string, std::string>>(&v)) {
        if (p->contains(key)) return p->at(key);
    }
    return toString(v);
}