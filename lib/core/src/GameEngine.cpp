#include "GameEngine.h"
#include <algorithm>
#include <cctype>
#include <charconv>
#include "GameSpecification.h"

namespace {

constexpr size_t LONGEST_ANSWER = 500;
constexpr int RULES_BEFORE_BREAK = 200;
constexpr size_t MOST_EVENTS_IN_A_TICK = 1000;
constexpr auto LONGEST_TICK = std::chrono::milliseconds(20);

std::string trim(const std::string& s) {
    const auto first = s.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) return "";
    return s.substr(first, s.find_last_not_of(" \t\r\n") - first + 1);
}

bool sameText(const std::string& a, const std::string& b) {
    return std::equal(a.begin(), a.end(), b.begin(), b.end(), [](unsigned char x, unsigned char y) {
        return std::tolower(x) == std::tolower(y);
    });
}

std::optional<int> toNumber(const std::string& text) {
    int number = 0;
    const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), number);
    if (error != std::errc{} || end != text.data() + text.size()) return std::nullopt;
    return number;
}

// The choice that an answer means, either by its text or by its position in the list
std::optional<std::string> pickChoice(const std::vector<std::string>& choices, const std::string& answer) {
    for (const auto& choice : choices) if (choice == answer) return choice;
    for (const auto& choice : choices) if (sameText(trim(choice), answer)) return choice;
    if (const auto position = toNumber(answer); position && *position >= 1 && *position <= static_cast<int>(choices.size())) {
        return choices[*position - 1];
    }
    return std::nullopt;
}

} // namespace

GameEngine::GameEngine(std::shared_ptr<const GameSpecification> spec, const Settings& settings)
    : spec_(std::move(spec)), state_(spec_), executer_(state_, this) {
    state_.setConfiguration(settings);
}

GameEngine::~GameEngine() {
    task_ = {};
    state_.forgetPeople();
}

void GameEngine::addPlayer(const std::string& name) { state_.addPlayer(User(name)); }
void GameEngine::addAudience(const std::string& name) { state_.addAudience(User(name)); }

void GameEngine::removePerson(const std::string& name) {
    // Rules that wait for this person see that they are gone, and carry on without them
    state_.removePlayer(name);
    state_.removeAudience(name);
}

void GameEngine::start(TimePoint now) {
    if (started_) return;
    started_ = true;
    task_ = play();
    tick(now);
}

Task GameEngine::play() {
    for (const auto& rule : spec_->rules) {
        Task task = executer_.run(rule);
        while (!task.resume()) co_yield Pause{};
    }
}

void GameEngine::tick(TimePoint now) {
    now_ = now;
    if (!started_ || over_) return;
    rulesThisTick_ = 0;
    tickStarted_ = GameClock::now();
    try {
        if (!task_.resume()) return;
        show(GameOver{});
    } catch (const std::exception& e) {
        for (const auto& question : questions_) show(GamePromptClosed{question.prompt.id, question.prompt.person, true});
        show(GameOver{e.what()});
    }
    over_ = true;
    questions_.clear();
}

std::optional<std::string> GameEngine::answer(const std::string& name, const std::string& text, std::optional<int> id) {
    const auto question = std::find_if(questions_.begin(), questions_.end(), [&](const Question& q) {
        return q.prompt.person == name && !q.answer && (!id || q.prompt.id == *id);
    });
    if (question == questions_.end()) return "There is no question for you to answer right now.";
    if (question->until && now_ >= *question->until) return "The time to answer is up.";

    const GamePrompt& prompt = question->prompt;
    const std::string given = trim(text);
    std::optional<std::string> accepted;
    std::string problem;
    switch (prompt.kind) {
        case GamePrompt::Kind::Choice:
        case GamePrompt::Kind::Vote:
            accepted = pickChoice(prompt.choices, given);
            problem = "That isn't one of the choices.";
            break;
        case GamePrompt::Kind::Text:
            if (!given.empty() && given.size() <= LONGEST_ANSWER) accepted = given;
            problem = given.empty() ? "The answer is empty." : "That answer is too long.";
            break;
        case GamePrompt::Kind::Range:
            if (const auto number = toNumber(given); number && *number >= prompt.min && *number <= prompt.max) {
                accepted = std::to_string(*number);
            }
            problem = "The answer should be a whole number from " + std::to_string(prompt.min) +
                      " to " + std::to_string(prompt.max) + ".";
            break;
    }
    if (!accepted) return problem;
    question->answer = accepted;
    show(GamePromptClosed{prompt.id, prompt.person, false});
    return std::nullopt;
}

std::vector<GamePrompt> GameEngine::openPrompts(const std::string& name) const {
    std::vector<GamePrompt> open;
    for (const auto& question : questions_) {
        if (question.prompt.person != name || question.answer) continue;
        open.push_back(question.prompt);
        open.back().seconds = secondsLeft(question);
    }
    return open;
}

GameOutput GameEngine::takeOutput() { return std::exchange(output_, {}); }

bool GameEngine::needsBreak() {
    // Looking at the clock is only worth it now and then, and a short game never has to pause
    if (++rulesThisTick_ % RULES_BEFORE_BREAK != 0) return false;
    if (output_.events.size() >= MOST_EVENTS_IN_A_TICK) return true; // every client has to read these
    return GameClock::now() - tickStarted_ >= LONGEST_TICK;
}

int GameEngine::ask(GamePrompt prompt, std::optional<TimePoint> until) {
    prompt.id = nextId_++;
    questions_.push_back({std::move(prompt), until, std::nullopt});
    Question& question = questions_.back();
    question.prompt.seconds = secondsLeft(question);
    if (state_.hasPerson(question.prompt.person)) show(question.prompt);
    return question.prompt.id;
}

bool GameEngine::isWaiting(int id) const {
    const Question* question = findQuestion(id);
    return question && !question->answer && state_.hasPerson(question->prompt.person);
}

std::optional<std::string> GameEngine::finish(int id) {
    Question* question = findQuestion(id);
    if (!question) return std::nullopt;
    auto answer = question->answer;
    if (!answer) show(GamePromptClosed{id, question->prompt.person, true});
    questions_.erase(questions_.begin() + (question - questions_.data()));
    return answer;
}

std::optional<int> GameEngine::secondsLeft(const Question& question) const {
    if (!question.until) return std::nullopt;
    const auto left = std::chrono::ceil<std::chrono::seconds>(*question.until - now_).count();
    return static_cast<int>(std::max<long long>(0, left));
}

GameEngine::Question* GameEngine::findQuestion(int id) {
    const auto it = std::find_if(questions_.begin(), questions_.end(), [&](const Question& q) { return q.prompt.id == id; });
    return it == questions_.end() ? nullptr : &*it;
}

const GameEngine::Question* GameEngine::findQuestion(int id) const {
    return const_cast<GameEngine*>(this)->findQuestion(id);
}
