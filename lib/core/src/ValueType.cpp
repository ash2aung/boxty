#include "ValueType.h"
#include <algorithm>
#include <vector>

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
    Map* map = fields();
    if (!map) {
        throw std::runtime_error("ValueTypeWrapper: value is not a map");
    }

    return (*map)[key].get();
}

const ValueTypeWrapper& ValueTypeWrapper::at(const std::string& key) const {
    const Map* map = fields();
    if (!map) {
        throw std::runtime_error("ValueTypeWrapper: value is not a map");
    }

    auto it = map->find(key);
    if (it == map->end()) {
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
     if (const Map *val = fields())

    {
        return *val;
    }
    else
    {
        throw std::runtime_error("implicit conversion to map failed");
    }
}

ValueTypeWrapper::operator const Map&() const{
   if (const Map *val = fields())
    {
        return *val;
    }
    else
    {
        throw std::runtime_error("implicit conversion to read-only map failed");
    }
}

ValueTypeWrapper::operator Map&(){
   if (auto *val = fields())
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

// Helper methods

ValueMap* ValueTypeWrapper::fields() {
    if (auto* person = boost::variant2::get_if<PersonRef>(&value)) return person->fields.get();
    return boost::variant2::get_if<Map>(&value);
}

const ValueMap* ValueTypeWrapper::fields() const {
    if (auto* person = boost::variant2::get_if<PersonRef>(&value)) return person->fields.get();
    return boost::variant2::get_if<Map>(&value);
}

ValueList* ValueTypeWrapper::items() { return boost::variant2::get_if<List>(&value); }
const ValueList* ValueTypeWrapper::items() const { return boost::variant2::get_if<List>(&value); }

bool ValueTypeWrapper::isPerson() const {
    return boost::variant2::holds_alternative<PersonRef>(value);
}

bool ValueTypeWrapper::isEmptyMap() const {
    const Map* map = fields();
    return map && map->empty();
}

namespace {

const double* numberOf(const ValueTypeWrapper& v, double& store) {
    if (auto* i = boost::variant2::get_if<int>(&v.value)) { store = *i; return &store; }
    if (auto* d = boost::variant2::get_if<double>(&v.value)) { store = *d; return &store; }
    return nullptr;
}

// Maps are unordered, so anything that shows or compares one goes through its sorted keys.
std::vector<std::string> sortedKeys(const ValueMap& map) {
    std::vector<std::string> keys;
    keys.reserve(map.size());
    for (const auto& [key, _] : map) keys.push_back(key);
    std::sort(keys.begin(), keys.end());
    return keys;
}

std::string numberText(double v) {
    std::ostringstream oss;
    oss << v;
    return oss.str();
}

} // namespace

bool ValueTypeWrapper::equals(const ValueTypeWrapper& a, const ValueTypeWrapper& b) {
    double numA = 0, numB = 0;
    if (numberOf(a, numA) && numberOf(b, numB)) return numA == numB;
    if (a.value.index() != b.value.index()) return false;

    return boost::variant2::visit(Overload{
        [&](const List& listA) {
            const auto& listB = *b.items();
            return std::equal(listA.begin(), listA.end(), listB.begin(), listB.end(),
                [](const auto& x, const auto& y) { return equals(x.get(), y.get()); });
        },
        [&](const Map& mapA) {
            const auto& mapB = *b.fields();
            if (mapA.size() != mapB.size()) return false;
            return std::all_of(mapA.begin(), mapA.end(), [&](const auto& entry) {
                auto it = mapB.find(entry.first);
                return it != mapB.end() && equals(entry.second.get(), it->second.get());
            });
        },
        // Two people are equal only when they are the same person.
        [&](const PersonRef& person) {
            return person.fields == boost::variant2::get<PersonRef>(b.value).fields;
        },
        [&]<typename T>(const T& valA) { return valA == boost::variant2::get<T>(b.value); }
    }, a.value);
}

bool ValueTypeWrapper::lessThan(const ValueTypeWrapper& a, const ValueTypeWrapper& b) {
    double numA = 0, numB = 0;
    if (numberOf(a, numA) && numberOf(b, numB)) return numA < numB;
    if (a.value.index() != b.value.index()) return a.value.index() < b.value.index();

    return boost::variant2::visit(Overload{
        [&](const List& listA) {
            const auto& listB = *b.items();
            return std::lexicographical_compare(listA.begin(), listA.end(), listB.begin(), listB.end(),
                [](const auto& x, const auto& y) { return lessThan(x.get(), y.get()); });
        },
        [&](const Map& mapA) {
            const auto& mapB = *b.fields();
            const auto keysA = sortedKeys(mapA), keysB = sortedKeys(mapB);
            for (size_t i = 0; i < std::min(keysA.size(), keysB.size()); ++i) {
                if (keysA[i] != keysB[i]) return keysA[i] < keysB[i];
                const auto& x = mapA.at(keysA[i]).get();
                const auto& y = mapB.at(keysB[i]).get();
                if (lessThan(x, y)) return true;
                if (lessThan(y, x)) return false;
            }
            return keysA.size() < keysB.size();
        },
        [&](const PersonRef&) { return toDisplay(a) < toDisplay(b); },
        [&]<typename T>(const T& valA) { return valA < boost::variant2::get<T>(b.value); }
    }, a.value);
}

std::string ValueTypeWrapper::toString(const ValueTypeWrapper& value) {
    return boost::variant2::visit(Overload{
        [](int v) -> std::string { return std::to_string(v); },
        [](double v) -> std::string { return numberText(v); },
        [](bool v) -> std::string { return v ? "true" : "false"; },
        [](const std::string& v) -> std::string { return v; },
        [](const List& list) -> std::string {
            std::string out = "[";
            for (size_t i = 0; i < list.size(); ++i) {
                if (i > 0) out += ", ";
                out += toString(list[i].get());
            }
            return out + "]";
        },
        [](const Map& map) -> std::string {
            std::string out = "{";
            for (const auto& key : sortedKeys(map)) {
                if (out.size() > 1) out += ", ";
                out += key + ": " + toString(map.at(key).get());
            }
            return out + "}";
        },
        [&](const PersonRef&) -> std::string { return toDisplay(value); }
    }, value.value);
}

std::string ValueTypeWrapper::toDisplay(const ValueTypeWrapper& value) {
    if (const List* list = value.items()) {
        std::string out;
        for (size_t i = 0; i < list->size(); ++i) {
            if (i > 0) out += ", ";
            out += toDisplay((*list)[i].get());
        }
        return out;
    }
    if (const Map* map = value.fields()) {
        if (auto it = map->find("name"); it != map->end()) return toDisplay(it->second.get());
        if (value.isPerson()) return "someone";
    }
    return toString(value);
}

std::string ValueTypeWrapper::kindOf(const ValueTypeWrapper& value) {
    return boost::variant2::visit(Overload{
        [](int) { return std::string("a number"); },
        [](double) { return std::string("a number"); },
        [](bool) { return std::string("true or false"); },
        [](const std::string&) { return std::string("text"); },
        [](const List&) { return std::string("a list"); },
        [](const Map&) { return std::string("a map"); },
        [](const PersonRef&) { return std::string("a person"); }
    }, value.value);
}

namespace {

constexpr size_t LARGEST_VALUE = 2'000'000; // items and characters together
constexpr int DEEPEST_VALUE = 250;          // more than an upload can have

void addSize(const ValueTypeWrapper& value, size_t& size, int depth);

void addSize(const ValueList& list, size_t& size, int depth) {
    for (const auto& item : list) addSize(item.get(), size, depth + 1);
}

void addSize(const ValueTypeWrapper& value, size_t& size, int depth) {
    if (depth > DEEPEST_VALUE) throw std::runtime_error("A value has too many lists or maps inside each other");
    ++size;
    if (const auto* text = boost::variant2::get_if<std::string>(&value.value)) size += text->size();
    if (const auto* list = value.items()) addSize(*list, size, depth);
    // A person is shared and not copied, so their fields don't count
    if (const auto* map = value.fields(); map && !value.isPerson()) {
        for (const auto& [key, item] : *map) {
            size += key.size();
            addSize(item.get(), size, depth + 1);
        }
    }
    if (size > LARGEST_VALUE) throw std::runtime_error("A value got too large");
}

} // namespace

void ValueTypeWrapper::checkSize(const ValueTypeWrapper& value) {
    size_t size = 0;
    addSize(value, size, 0);
}

void ValueTypeWrapper::checkSize(const List& list) {
    size_t size = 0;
    addSize(list, size, 0);
    if (size > LARGEST_VALUE) throw std::runtime_error("A value got too large");
}
