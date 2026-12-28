#include "RuleVisitor.h"
#include "ExpressionParser.h"
#include <algorithm>
#include <climits>
#include <map>
#include <stdexcept>

namespace {

[[noreturn]] void fail(const std::string& message) { throw std::runtime_error(message); }

std::vector<std::string> labels(const ValueList& choices) {
    std::vector<std::string> out;
    for (const auto& choice : choices) out.push_back(ValueTypeWrapper::toDisplay(choice.get()));
    if (out.empty()) fail("A question has no choices to pick from");
    return out;
}

} // namespace

// ---------------------------------------------------------------------------------------------
// Helpers
// ---------------------------------------------------------------------------------------------

ValueTypeWrapper RuleExecuter::evaluate(const Expression& e) const {
    ExpressionEvaluator eval = evaluator();
    return evaluateExpression(e, eval);
}

std::string RuleExecuter::text(const Expression& e) const {
    return ValueTypeWrapper::toDisplay(evaluate(e));
}

RuleHost& RuleExecuter::screen() const {
    if (!host) fail("This rule needs a running game");
    return *host;
}

bool RuleExecuter::needsBreak() const { return host && host->needsBreak(); }

bool RuleExecuter::timeIsUp() const {
    return deadline && host && host->now() >= *deadline;
}

RuleExecuter RuleExecuter::withName(const std::string& name, const ValueTypeWrapper& value) const {
    RuleExecuter inner = *this;
    inner.scope = std::make_shared<Scope>(Scope{name, value, scope});
    return inner;
}

std::vector<ValueTypeWrapper*> RuleExecuter::places(const Target& target) const {
    std::vector<ValueTypeWrapper*> found;
    for (const Scope* s = scope.get(); s && found.empty(); s = s->parent.get()) {
        if (s->name != target[0]) continue;
        // A loop variable holds a copy unless it is a person, so changing a copy would do nothing.
        if (!s->value.isPerson() || target.size() == 1) {
            fail("'" + target[0] + "' only exists inside its loop, so rules can't change it");
        }
        // The person's fields are shared, so changing them through this copy changes the person.
        found.push_back(const_cast<ValueTypeWrapper*>(&s->value));
    }
    if (found.empty()) found.push_back(&context.changeable(target[0]));

    for (size_t i = 1; i < target.size(); ++i) {
        const std::string& key = target[i];
        std::vector<ValueTypeWrapper*> next;
        auto step = [&](ValueTypeWrapper& value) {
            ValueMap* fields = value.fields();
            if (!fields) fail("'" + key + "' can't be set on " + ValueTypeWrapper::kindOf(value));
            if (value.isPerson() && key == "name") fail("Rules can't change a person's name");
            next.push_back(&(*fields)[key].get());
        };
        for (ValueTypeWrapper* value : found) {
            ValueList* items = value->items();
            if (!items) step(*value);
            else if (key == "elements") next.push_back(value);
            else for (auto& item : *items) step(item.get());
        }
        found = std::move(next);
    }
    return found;
}

void RuleExecuter::assign(const Target& target, const ValueTypeWrapper& value) const {
    ValueTypeWrapper::checkSize(value);
    for (ValueTypeWrapper* place : places(target)) {
        // The game around the rules adds and removes people, so these have to stay lists
        if (context.isListOfPeople(*place) && !value.items()) fail("'" + target[0] + "' has to be a list");
        *place = value;
    }
}

ValueList& RuleExecuter::listAt(const std::string& name, const char* rule) const {
    const auto found = places(parseQualifiedName(name));
    if (found.size() != 1) fail(std::string(rule) + ": '" + name + "' is more than one list");
    if (!found[0]->items()) fail(std::string(rule) + ": '" + name + "' is not a list");
    return *found[0]->items();
}

std::vector<std::string> RuleExecuter::peopleIn(const ValueTypeWrapper& value) const {
    std::vector<std::string> names;
    if (const auto* list = value.items()) {
        for (const auto& item : *list) {
            for (auto& name : peopleIn(item.get())) names.push_back(std::move(name));
        }
        return names;
    }
    if (!value.isPerson()) fail("Expected a player, but got " + ValueTypeWrapper::kindOf(value));
    return {ValueTypeWrapper::toDisplay(value)};
}

std::vector<std::string> RuleExecuter::askedPeople(const Recipients& recipients) const {
    if (recipients.kind == Recipients::Kind::People) return peopleIn(evaluate(recipients.people));
    return peopleIn(ValueTypeWrapper(ValueType(context.players())));
}

std::string RuleExecuter::onePerson(const std::string& name) const {
    const auto people = peopleIn(evaluate(parseExpression(name)));
    if (people.size() != 1) fail("'" + name + "' should be one player");
    return people[0];
}

std::optional<TimePoint> RuleExecuter::answerBy(const std::optional<Expression>& timeout) const {
    if (!timeout) return deadline;
    ExpressionEvaluator eval = evaluator();
    const TimePoint own = screen().now() + std::chrono::seconds(std::max(0, evaluateInt(*timeout, eval)));
    return deadline ? std::min(own, *deadline) : own;
}

// ---------------------------------------------------------------------------------------------
// Rules that finish at once
// ---------------------------------------------------------------------------------------------

void RuleExecuter::operator()(const Extend& rule) {
    // Evaluated first, so a list can be extended with part of itself
    ExpressionEvaluator eval = evaluator();
    const ValueList added = evaluateList(rule.expression, eval);
    ValueList& list = listAt(rule.list_name, "extend");
    ListOperations::extend(list, added);
    ValueTypeWrapper::checkSize(list);
}

void RuleExecuter::operator()(const Reverse& rule) {
    ListOperations::reverse(listAt(rule.list_name, "reverse"));
}

void RuleExecuter::operator()(const Shuffle& rule) {
    ListOperations::shuffle(listAt(rule.list_name, "shuffle"));
}

void RuleExecuter::operator()(const Sort& rule) {
    ListOperations::sort(listAt(rule.list_name, "sort"), rule.key);
}

void RuleExecuter::operator()(const Discard& rule) {
    ExpressionEvaluator eval = evaluator();
    const int count = evaluateInt(rule.expression, eval);
    ListOperations::discard(count, listAt(rule.list_name, "discard"));
}

void RuleExecuter::operator()(const Deal& rule) {
    ExpressionEvaluator eval = evaluator();
    const int count = evaluateInt(rule.count, eval);
    const ValueList cards = evaluateList(rule.source, eval);

    // Dealing from a variable takes the cards out of it. Constants can be dealt from but not emptied.
    Target source;
    if (auto* id = std::get_if<IdentifierExpression>(&rule.source.type)) source = {*id};
    if (auto* path = std::get_if<CompoundExpression>(&rule.source.type)) source = path->exprs;

    Target target = rule.targets == "all" ? Target{"players"} : parseQualifiedName(rule.targets);
    const ValueTypeWrapper aimed = evaluate(parseExpression(rule.targets == "all" ? "players" : rule.targets));
    const bool isPeople = aimed.isPerson() ||
        (aimed.items() && !aimed.items()->empty() &&
         std::all_of(aimed.items()->begin(), aimed.items()->end(), [](const auto& v) { return v.get().isPerson(); }));
    if (isPeople) {
        if (source.empty()) fail("deal: name the list to deal into, such as player.hand");
        target.push_back(source.back());
    }

    const auto hands = places(target);
    std::vector<std::string> order;
    std::map<std::string, List> dealt;
    for (size_t i = 0; i < hands.size(); ++i) order.push_back(std::to_string(i));
    ListOperations::deal(dealt, count, order, cards);
    for (size_t i = 0; i < hands.size(); ++i) {
        if (auto* s = boost::variant2::get_if<std::string>(&hands[i]->value); s && s->empty()) {
            hands[i]->value = ValueList{}; // a list that hadn't been set yet
        }
        if (!hands[i]->items()) fail("deal: '" + rule.targets + "' is not a list");
        ListOperations::extend(*hands[i]->items(), dealt[order[i]]);
    }

    const size_t taken = std::min<size_t>(static_cast<size_t>(count) * hands.size(), INT_MAX);
    const bool isConstant = !source.empty() && context.getConstants().fields()->contains(source[0]);
    if (!source.empty() && !isConstant) {
        for (ValueTypeWrapper* place : places(source)) {
            if (place->items()) ListOperations::discard(static_cast<int>(taken), *place->items());
        }
    }
}

void RuleExecuter::operator()(const AssignmentRule& rule){
    assign(rule.identifier, evaluate(rule.expression));
}

void RuleExecuter::operator()(const MessageRule& rule) {
    const std::string content = text(rule.content);
    switch (rule.target.kind) {
        case Recipients::Kind::Everyone:
            screen().show(GameMessage{GameMessage::To::Everyone, "", content});
            return;
        case Recipients::Kind::MainScreen:
            screen().show(GameMessage{GameMessage::To::MainScreen, "", content});
            return;
        case Recipients::Kind::People:
            for (const auto& name : askedPeople(rule.target)) {
                screen().show(GameMessage{GameMessage::To::Person, name, content});
            }
    }
}

void RuleExecuter::operator()(const Scores& rule) {
    if (rule.keys.empty()) fail("scores: name at least one attribute to show");
    ValueList people = context.players();
    std::stable_sort(people.begin(), people.end(), [&](const auto& a, const auto& b) {
        const auto x = memberOf(a.get(), rule.keys[0]), y = memberOf(b.get(), rule.keys[0]);
        return rule.ascending ? ValueTypeWrapper::lessThan(x, y) : ValueTypeWrapper::lessThan(y, x);
    });
    GameScores board{rule.keys, {}};
    for (const auto& person : people) {
        GameScores::Row row{ValueTypeWrapper::toDisplay(person.get()), {}};
        for (const auto& key : rule.keys) row.values.push_back(ValueTypeWrapper::toDisplay(memberOf(person.get(), key)));
        board.rows.push_back(std::move(row));
    }
    screen().show(std::move(board));
}

// ---------------------------------------------------------------------------------------------
// Rules that can wait
// ---------------------------------------------------------------------------------------------

Task RuleExecuter::run(const RuleStructure& rule) {
    if (needsBreak()) co_yield Pause{};
    Task task = std::visit([&](const auto& data) -> Task {
        if constexpr (requires { start(data); }) return start(data);
        else { (*this)(data); return Task{}; }
    }, rule.data);
    while (!task.resume()) co_yield Pause{};
}

Task RuleExecuter::runAll(const Rules& rules) {
    for (const auto& rule : rules) {
        if (timeIsUp()) co_return;
        Task task = run(*rule);
        while (!task.resume()) co_yield Pause{};
    }
}

Task RuleExecuter::start(const ControlStructs::Block& rule) {
    return runAll(rule.ruleList_);
}

Task RuleExecuter::start(const ControlStructs::ForEach& rule) {
    ExpressionEvaluator eval = evaluator();
    const ValueList list = evaluateList(rule.expression_, eval);
    for (const auto& item : list) {
        if (timeIsUp()) co_return;
        RuleExecuter inner = withName(rule.identifier_, item.get());
        Task body = inner.runAll(rule.ruleList_);
        while (!body.resume()) co_yield Pause{};
        if (needsBreak()) co_yield Pause{};
    }
}

Task RuleExecuter::start(const ControlStructs::Match& rule) {
    const ValueTypeWrapper value = evaluate(*rule.expression_);
    if (rule.allowed_) {
        ExpressionEvaluator eval = evaluator();
        const ValueList allowed = evaluateList(*rule.allowed_, eval);
        if (std::none_of(allowed.begin(), allowed.end(), [&](const auto& v) {
                return ValueTypeWrapper::equals(v.get(), value); })) {
            fail("switch: '" + ValueTypeWrapper::toDisplay(value) + "' is not one of the allowed values");
        }
    }
    for (const auto& [candidate, rules] : rule.candidates_) {
        if (!ValueTypeWrapper::equals(value, evaluate(*candidate))) continue;
        Task body = runAll(rules);
        while (!body.resume()) co_yield Pause{};
        co_return;
    }
}

Task RuleExecuter::start(const ControlStructs::Loop& rule) {
    while (!timeIsUp()) {
        ExpressionEvaluator eval = evaluator();
        if (!evaluateBool(*rule.loopCondition_, eval)) co_return;
        Task body = runAll(rule.ruleList_);
        while (!body.resume()) co_yield Pause{};
        if (needsBreak()) co_yield Pause{};
    }
}

Task RuleExecuter::start(const ControlStructs::ParallelForEach& rule) {
    ExpressionEvaluator eval = evaluator();
    const ValueList list = evaluateList(rule.expression_, eval);

    // The executers must stay where they are, because the tasks keep pointing at them.
    std::vector<std::unique_ptr<RuleExecuter>> executers;
    std::vector<Task> branches;
    for (const auto& item : list) {
        executers.push_back(std::make_unique<RuleExecuter>(withName(rule.identifier_, item.get())));
        branches.push_back(executers.back()->runAll(rule.ruleList_));
    }
    for (;;) {
        bool allDone = true;
        for (Task& branch : branches) allDone = branch.resume() && allDone;
        if (allDone) co_return;
        co_yield Pause{};
    }
}

Task RuleExecuter::start(const ControlStructs::InParallel& rule) {
    std::vector<Task> branches;
    for (const auto& inner : rule.ruleList_) branches.push_back(run(*inner));
    for (;;) {
        bool allDone = true;
        for (Task& branch : branches) allDone = branch.resume() && allDone;
        if (allDone) co_return;
        co_yield Pause{};
    }
}

Task RuleExecuter::start(const ControlStructs::Timed& rule) {
    using Mode = ControlStructs::Timed::Mode;
    ExpressionEvaluator eval = evaluator();
    const TimePoint end = screen().now() + std::chrono::seconds(std::max(0, evaluateInt(rule.duration_, eval)));
    std::optional<Target> flag;
    if (rule.flag_) {
        flag = parseQualifiedName(*rule.flag_);
        assign(*flag, ValueTypeWrapper(false));
    }
    auto raiseFlag = [&] {
        if (!flag || screen().now() < end) return;
        assign(*flag, ValueTypeWrapper(true));
        flag.reset();
    };

    RuleExecuter inner = *this;
    if (rule.mode_ != Mode::Track) inner.deadline = deadline ? std::min(end, *deadline) : end;
    Task body = inner.runAll(rule.ruleList_);
    for (;;) {
        raiseFlag();
        if (body.resume()) break;
        co_yield Pause{};
    }
    while (rule.mode_ == Mode::Exactly && screen().now() < end && !timeIsUp()) co_yield Pause{};
    raiseFlag();
}

// ---------------------------------------------------------------------------------------------
// Input
// ---------------------------------------------------------------------------------------------

template <typename Convert>
Task RuleExecuter::askOne(GamePrompt prompt, std::string targetVar,
                          const std::optional<Expression>& timeout, Convert convert) {
    const Target target = parseQualifiedName(targetVar);
    // Cleared first, so an answer from an earlier round can't be mistaken for this one.
    assign(target, ValueTypeWrapper(std::string{}));
    const auto until = answerBy(timeout);
    const int id = screen().ask(std::move(prompt), until);
    while (screen().isWaiting(id) && !(until && screen().now() >= *until)) co_yield Pause{};
    if (const auto answer = screen().finish(id)) assign(target, convert(*answer));
}

Task RuleExecuter::start(const InputChoiceRule& rule) {
    ExpressionEvaluator eval = evaluator();
    const ValueList choices = evaluateList(rule.choices, eval);
    GamePrompt prompt;
    prompt.kind = GamePrompt::Kind::Choice;
    prompt.person = onePerson(rule.player);
    prompt.prompt = text(rule.prompt);
    prompt.choices = labels(choices);
    return askOne(prompt, rule.targetVar, rule.timeout, [choices, names = prompt.choices](const std::string& answer) {
        const auto at = std::find(names.begin(), names.end(), answer) - names.begin();
        return choices.at(at).get();
    });
}

Task RuleExecuter::start(const InputTextRule& rule) {
    GamePrompt prompt;
    prompt.kind = GamePrompt::Kind::Text;
    prompt.person = onePerson(rule.player);
    prompt.prompt = text(rule.prompt);
    return askOne(prompt, rule.targetVar, rule.timeout, [](const std::string& answer) { return ValueTypeWrapper(answer); });
}

Task RuleExecuter::start(const InputRangeRule& rule) {
    GamePrompt prompt;
    prompt.kind = GamePrompt::Kind::Range;
    prompt.person = onePerson(rule.player);
    prompt.prompt = text(rule.prompt);
    std::tie(prompt.min, prompt.max) = rule.range;
    if (rule.lowLabel) prompt.lowLabel = text(*rule.lowLabel);
    if (rule.highLabel) prompt.highLabel = text(*rule.highLabel);
    return askOne(prompt, rule.targetVar, rule.timeout, [](const std::string& answer) { return ValueTypeWrapper(std::stoi(answer)); });
}

Task RuleExecuter::start(const InputVoteRule& rule) {
    ExpressionEvaluator eval = evaluator();
    const std::vector<std::string> names = labels(evaluateList(rule.choices, eval));
    const Target target = parseQualifiedName(rule.targetVar);
    ValueMap counts;
    for (const auto& name : names) counts[name] = ValueTypeWrapper(0);
    assign(target, ValueTypeWrapper(ValueType(counts)));

    const auto until = answerBy(rule.timeout);
    std::vector<std::pair<int, std::string>> open; // question id and voter
    for (const auto& person : askedPeople(rule.players)) {
        GamePrompt prompt;
        prompt.kind = GamePrompt::Kind::Vote;
        prompt.person = person;
        prompt.prompt = text(rule.prompt);
        prompt.choices = names;
        open.emplace_back(screen().ask(std::move(prompt), until), person);
    }
    for (;;) {
        const bool timedOut = until && screen().now() >= *until;
        std::erase_if(open, [&](const auto& vote) {
            if (screen().isWaiting(vote.first) && !timedOut) return false;
            if (const auto answer = screen().finish(vote.first)) {
                counts[*answer] = ValueTypeWrapper(static_cast<int>(counts[*answer].get()) + 1);
                if (!rule.anonymous) {
                    screen().show(GameMessage{GameMessage::To::MainScreen, "", vote.second + " voted for " + *answer + "."});
                }
            }
            return true;
        });
        if (open.empty()) break;
        co_yield Pause{};
    }
    assign(target, ValueTypeWrapper(ValueType(std::move(counts))));
}

void execute_rule(const RuleStructure& structure, RuleExecuter& exec) {
    if (!exec.run(structure).resume()) fail("This rule has to wait, so it needs a running game");
}
