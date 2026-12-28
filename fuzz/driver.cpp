// A small coverage-guided fuzzer. Apple's compiler has the sanitizers and the coverage counters, but
// not libFuzzer, so this does the part that is missing: it changes known inputs, keeps the ones that
// reach new code, and saves the ones that break something.
//
//   fuzz_x [-seconds=60] [-timeout=5] [-memory=2048] [-longest=262144] [-seed=1] -out=<folder> <seeds>...
//   fuzz_x <file>...                 runs the files once, to reproduce a failure
//   fuzz_x -minimize=<file>          shrinks a failing input, and writes it to <file>.min
//
// The fuzz targets define LLVMFuzzerTestOneInput, the same function that libFuzzer calls.

#include <algorithm>
#include <chrono>
#include <csignal>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <map>
#include <random>
#include <string>
#include <string_view>
#include <vector>
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/resource.h>
#include <sys/time.h>
#include <sys/wait.h>
#include <unistd.h>
#ifdef __APPLE__
#include <mach/mach.h>
#endif

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size);

// The sanitizers read their options from these
// Freed memory is kept for a while to notice when it is used again. A child runs thousands of inputs, so
// keep less of it than usual, or it counts against the memory limit.
extern "C" __attribute__((used, visibility("default"))) const char* __asan_default_options() {
    return "handle_abort=1:abort_on_error=1:allocator_may_return_null=0:max_allocation_size_mb=2048:detect_stack_use_after_return=0:quarantine_size_mb=64";
}
extern "C" __attribute__((used, visibility("default"))) const char* __ubsan_default_options() {
    return "print_stacktrace=1:abort_on_error=1";
}

namespace {

namespace fs = std::filesystem;
using Clock = std::chrono::steady_clock;
using Input = std::string;

constexpr size_t LONGEST_INPUT = 256 * 1024; // -longest can only make it shorter
constexpr size_t LONGEST_KEPT = 8 * 1024; // longer inputs are tried, but are too slow to build on
constexpr int EXAMPLES_PER_FAILURE = 3;

struct Options {
    int seconds = 60;
    int timeout = 5;
    size_t memoryMb = 2048;
    size_t longest = LONGEST_INPUT;
    std::string program;
    uint64_t seed = 1;
    fs::path out;
    fs::path minimize;
    std::vector<fs::path> paths;
};

// ---------------------------------------------------------------------------------------------
// Coverage: the compiler puts one counter on every branch, and tells us where they are
// ---------------------------------------------------------------------------------------------

struct Region { uint8_t* begin; uint8_t* end; };
std::vector<Region>& regions() { static std::vector<Region> all; return all; }

// 1, 2, 3, 4-7, 8-15, 16-31, 32-127, 128+: how often counts too, but only roughly
uint8_t bucket(uint8_t n) {
    if (n <= 2) return n;
    if (n == 3) return 4;
    if (n < 8) return 8;
    if (n < 16) return 16;
    if (n < 32) return 32;
    return n < 128 ? 64 : 128;
}

class Coverage {
public:
    void clear() { for (auto r : regions()) std::memset(r.begin, 0, r.end - r.begin); }

    // True when the last input reached something for the first time
    bool addNew() {
        size_t offset = 0;
        bool isNew = false;
        for (auto r : regions()) {
            const size_t size = r.end - r.begin;
            if (seen_.size() < offset + size) seen_.resize(offset + size);
            for (size_t i = 0; i < size; ++i) {
                if (!r.begin[i]) continue;
                const uint8_t b = bucket(r.begin[i]);
                if (seen_[offset + i] & b) continue;
                if (!seen_[offset + i]) ++branches;
                seen_[offset + i] |= b;
                isNew = true;
            }
            offset += size;
        }
        return isNew;
    }

    size_t branches = 0;

private:
    std::vector<uint8_t> seen_;
};

// ---------------------------------------------------------------------------------------------
// Memory shared with the child, so that its input and its numbers survive when it dies
// ---------------------------------------------------------------------------------------------

struct Shared {
    uint64_t runs;
    size_t branches;
    size_t size;
    char data[LONGEST_INPUT];
};
Shared* shared = nullptr;

// ---------------------------------------------------------------------------------------------
// Limits
// ---------------------------------------------------------------------------------------------

Options options;
volatile sig_atomic_t secondsOnThisInput = 0;

size_t memoryInUse() {
#ifdef __APPLE__
    mach_task_basic_info info{};
    mach_msg_type_number_t count = MACH_TASK_BASIC_INFO_COUNT;
    task_info(mach_task_self(), MACH_TASK_BASIC_INFO, reinterpret_cast<task_info_t>(&info), &count);
    return info.resident_size;
#else
    rusage usage{};
    getrusage(RUSAGE_SELF, &usage);
    return static_cast<size_t>(usage.ru_maxrss) * 1024;
#endif
}

void say(const char* text) { [[maybe_unused]] auto n = write(2, text, std::strlen(text)); }

// Runs once a second. abort() makes the sanitizer print where the program was.
void onAlarm(int) {
    if (memoryInUse() > options.memoryMb * 1024 * 1024) { say("FAILURE: too much memory\n"); std::abort(); }
    if (++secondsOnThisInput > options.timeout) { say("FAILURE: too slow\n"); std::abort(); }
}

void startLimits() {
    std::signal(SIGALRM, onAlarm);
    itimerval everySecond{{1, 0}, {1, 0}};
    setitimer(ITIMER_REAL, &everySecond, nullptr);
}

void runOnce(const Input& input) {
    shared->size = std::min(input.size(), LONGEST_INPUT);
    std::memcpy(shared->data, input.data(), shared->size);
    secondsOnThisInput = 0;
    LLVMFuzzerTestOneInput(reinterpret_cast<const uint8_t*>(input.data()), input.size());
    ++shared->runs;
}

// ---------------------------------------------------------------------------------------------
// Changing inputs
// ---------------------------------------------------------------------------------------------

class Mutator {
public:
    explicit Mutator(uint64_t seed) : random_(seed) {}

    size_t below(size_t n) { return n ? random_() % n : 0; }

    // Words, numbers and symbols of the seeds are useful pieces for new inputs
    void learnWords(const Input& input) {
        for (size_t i = 0; i < input.size();) {
            size_t end = i;
            auto isWord = [&](char c) { return std::isalnum(static_cast<unsigned char>(c)) || c == '_' || c == '-'; };
            while (end < input.size() && isWord(input[end])) ++end;
            if (end == i) while (end < input.size() && std::ispunct(static_cast<unsigned char>(input[end])) && end - i < 3) ++end;
            if (end == i) { ++i; continue; }
            words_.push_back(input.substr(i, std::min<size_t>(end - i, 40)));
            i = end;
        }
        std::sort(words_.begin(), words_.end());
        words_.erase(std::unique(words_.begin(), words_.end()), words_.end());
    }

    Input change(Input input, const Input& other) {
        for (size_t left = 1 + below(4); left > 0; --left) {
            switch (below(12)) {
                case 0: changeByte(input); break;
                case 1: input.erase(below(input.size() + 1), 1 + below(1 + below(64))); break;
                case 2: insert(input, input.substr(below(input.size() + 1), 1 + below(64))); break;
                case 3: insert(input, word()); break;
                case 4: replaceWord(input, word()); break;
                case 5: replaceNumber(input); break;
                case 6: insert(input, other.substr(below(other.size() + 1), 1 + below(200))); break;
                case 7: case 8: replacePart(input, other); break;  // the same kind of part from another input
                case 9: replacePart(input, input); break;          // or from elsewhere in this one
                case 10: movePart(input); break;
                case 11: if (below(40) == 0) repeat(input); break;
            }
        }
        if (input.size() > options.longest) input.resize(options.longest);
        return input;
    }

private:
    using Range = std::pair<size_t, size_t>; // start and length

    std::mt19937_64 random_;
    std::vector<std::string> words_;

    std::string word() { return words_.empty() ? "0" : words_[below(words_.size())]; }

    void insert(Input& input, const std::string& text) { input.insert(below(input.size() + 1), text); }

    void changeByte(Input& input) {
        if (input.empty()) return;
        char& c = input[below(input.size())];
        if (below(2)) c = static_cast<char>(c ^ (1 << below(8)));
        else c = static_cast<char>(below(256));
    }

    Range runOf(const Input& input, int (*wanted)(int)) {
        size_t at = below(input.size());
        for (size_t tries = 0; tries < input.size() && !wanted(static_cast<unsigned char>(input[at])); ++tries) at = (at + 1) % input.size();
        size_t start = at, end = at;
        while (start > 0 && wanted(static_cast<unsigned char>(input[start - 1]))) --start;
        while (end < input.size() && wanted(static_cast<unsigned char>(input[end]))) ++end;
        return {start, end - start};
    }

    void replaceWord(Input& input, const std::string& with) {
        if (input.empty()) return;
        const auto [start, length] = runOf(input, std::isalnum);
        input.replace(start, length, with);
    }

    void replaceNumber(Input& input) {
        static const char* const numbers[] = {"0", "1", "-1", "2", "3", "7", "100", "1000", "99999", "100000", "2147483647",
            "-2147483648", "2147483646", "1073741824", "4294967296", "9223372036854775807", "18446744073709551615", "1e308", "0.5"};
        if (input.empty()) return;
        const auto [start, length] = runOf(input, std::isdigit);
        input.replace(start, length, numbers[below(std::size(numbers))]);
    }

    // A part is something between a pair of brackets or quotes, or a line
    Range part(const Input& input) {
        if (input.empty()) return {0, 0};
        size_t start = below(input.size());
        for (size_t tries = 0; tries < 400 && !std::strchr("{[(\"\n", input[start]); ++tries) start = (start + 1) % input.size();
        const char open = input[start];
        if (open == '"' || open == '\n') {
            const size_t end = input.find(open, start + 1);
            return {start, (end == Input::npos ? input.size() : end + (open == '"')) - start};
        }
        const char close = open == '{' ? '}' : open == '[' ? ']' : ')';
        int depth = 0;
        for (size_t end = start; end < input.size(); ++end) {
            if (input[end] == open) ++depth;
            if (input[end] == close && --depth == 0) return {start, end + 1 - start};
        }
        return {start, 1};
    }

    void replacePart(Input& input, const Input& from) {
        const Input source = from;
        const auto [start, length] = part(input);
        for (int tries = 0; tries < 20; ++tries) {
            const auto [otherStart, otherLength] = part(source);
            if (otherLength == 0 || (length && source[otherStart] != input[start])) continue;
            input.replace(start, length, source, otherStart, otherLength);
            return;
        }
    }

    void movePart(Input& input) {
        const auto [start, length] = part(input);
        const std::string text = input.substr(start, length);
        if (below(2)) input.erase(start, length);
        insert(input, text);
    }

    // Many copies of a piece in a row, or many brackets around one, to see what happens at the limits
    void repeat(Input& input) {
        const size_t times = size_t{1} << (4 + below(14));
        if (below(2)) {
            const auto [start, length] = part(input);
            const std::string openers[] = {"[", "(", "{", "!", "-", "{\"a\":", "!(", "{ "};
            const std::string closers[] = {"]", ")", "}", "", "", "}", ")", " }"};
            const size_t kind = below(std::size(openers));
            std::string before, after;
            for (size_t i = 0; i < times && before.size() + after.size() < options.longest; ++i) {
                before += openers[kind];
                after += closers[kind];
            }
            if (input.size() + before.size() + after.size() > options.longest) return;
            input.insert(start + length, after);
            input.insert(start, before);
        } else {
            const size_t start = below(input.size() + 1);
            const std::string piece = input.substr(start, 1 + below(12));
            std::string all;
            while (all.size() < times * piece.size() && input.size() + all.size() < options.longest && !piece.empty()) all += piece;
            input.insert(start, all);
        }
    }
};

// ---------------------------------------------------------------------------------------------
// Files
// ---------------------------------------------------------------------------------------------

Input readFile(const fs::path& path) {
    std::ifstream file(path, std::ios::binary);
    return Input(std::istreambuf_iterator<char>(file), {});
}

void writeFile(const fs::path& path, std::string_view text) {
    std::ofstream(path, std::ios::binary).write(text.data(), static_cast<std::streamsize>(text.size()));
}

std::string hashOf(std::string_view text) {
    uint64_t hash = 14695981039346656037u;
    for (unsigned char c : text) hash = (hash ^ c) * 1099511628211u;
    char name[17];
    std::snprintf(name, sizeof(name), "%016llx", static_cast<unsigned long long>(hash));
    return name;
}

// Every file that is named, or is in a folder that is named
std::vector<Input> readAll(const std::vector<fs::path>& paths) {
    std::vector<fs::path> files;
    for (const auto& path : paths) {
        if (fs::is_regular_file(path)) files.push_back(path);
        else for (const auto& entry : fs::directory_iterator(path)) if (entry.is_regular_file()) files.push_back(entry.path());
    }
    std::sort(files.begin(), files.end());
    std::vector<Input> inputs;
    for (const auto& file : files) inputs.push_back(readFile(file));
    return inputs;
}

// ---------------------------------------------------------------------------------------------
// The child does the fuzzing. The parent starts a new one whenever an input kills it.
// ---------------------------------------------------------------------------------------------

[[noreturn]] void fuzz(uint64_t seed, Clock::time_point end, bool runSeeds) {
    startLimits();
    Mutator mutator(seed);
    Coverage coverage;
    std::vector<Input> corpus;

    // After a failure the known inputs are only read for their coverage, so one that fails is skipped
    auto known = readAll(options.paths);
    const auto found = readAll({options.out / "corpus"});
    for (const auto& input : known) mutator.learnWords(input);
    if (!runSeeds) corpus = known;
    else for (const auto& input : known) { coverage.clear(); runOnce(input); coverage.addNew(); corpus.push_back(input); }
    for (const auto& input : found) { coverage.clear(); runOnce(input); coverage.addNew(); corpus.push_back(input); }
    if (corpus.empty()) corpus.push_back("");

    while (Clock::now() < end) {
        // Half of the time, build on something that was found recently
        const size_t recent = std::max<size_t>(1, corpus.size() / 5);
        const size_t pick = mutator.below(2) ? corpus.size() - 1 - mutator.below(recent) : mutator.below(corpus.size());
        const Input input = mutator.change(corpus[pick], corpus[mutator.below(corpus.size())]);
        coverage.clear();
        runOnce(input);
        if (!coverage.addNew()) continue;
        shared->branches = coverage.branches;
        if (input.size() > LONGEST_KEPT) continue;
        writeFile(options.out / "corpus" / hashOf(input), input);
        corpus.push_back(input);
    }
    _exit(0);
}

// Runs `work` in a child whose error output goes to `log`. Returns true when it ended normally.
template <typename Work>
bool inChild(const fs::path& log, Work work) {
    const pid_t child = fork();
    if (child == 0) {
        const int file = open(log.c_str(), O_CREAT | O_TRUNC | O_WRONLY, 0644);
        const int nowhere = open("/dev/null", O_WRONLY);
        dup2(file, 2);
        dup2(nowhere, 1);
        work();
        _exit(0);
    }
    int status = 0;
    while (waitpid(child, &status, 0) < 0 && errno == EINTR) {}
    return WIFEXITED(status) && WEXITSTATUS(status) == 0;
}

// Runs one input in a new process. Slower, but a stack that overflows is only reported this way.
bool inNewProcess(const fs::path& input, const fs::path& log) {
    return inChild(log, [&] {
        const std::string timeout = "-timeout=" + std::to_string(options.timeout), memory = "-memory=" + std::to_string(options.memoryMb);
        execl(options.program.c_str(), options.program.c_str(), timeout.c_str(), memory.c_str(), input.c_str(), nullptr);
        _exit(2);
    });
}

// One line that is the same for every input that fails in the same place
std::string failureIn(const fs::path& log) {
    std::ifstream file(log);
    std::string summary = "unknown";
    bool isOverflow = false;
    std::map<std::string, int> functions; // a stack overflow is named after the function it is full of
    for (std::string line; std::getline(file, line);) {
        if (line.starts_with("FAILURE: ")) return line;
        if (line.find("terminating due to") != std::string::npos) return line.substr(0, 200);
        if (line.find("Assertion failed") != std::string::npos) return line.substr(0, 200);
        if (const auto at = line.find("runtime error: "); at != std::string::npos) {
            // The numbers are different every time, the place isn't
            std::string what = line.substr(line.rfind('/', at) + 1, 160);
            const size_t message = what.find("runtime error: ");
            what.erase(std::remove_if(what.begin() + static_cast<std::ptrdiff_t>(message), what.end(), [](unsigned char c) { return std::isdigit(c); }), what.end());
            return what;
        }
        if (line.starts_with("SUMMARY: ")) summary = line.substr(0, 250);
        if (line.find("ERROR: AddressSanitizer: stack-overflow") != std::string::npos) isOverflow = true;
        if (const auto at = line.find(" in "); isOverflow && line.starts_with("    #") && at != std::string::npos) ++functions[line.substr(at + 4, 120)];
    }
    if (!isOverflow || functions.empty()) return summary;
    const auto most = std::max_element(functions.begin(), functions.end(), [](const auto& a, const auto& b) { return a.second < b.second; });
    return "stack overflow in " + most->first;
}

int fuzzAll() {
    fs::create_directories(options.out / "corpus");
    fs::create_directories(options.out / "failures");
    const auto start = Clock::now();
    const auto end = start + std::chrono::seconds(options.seconds);
    std::map<std::string, int> failures;
    const fs::path log = options.out / "last.log";
    const auto seeds = readAll(options.paths);
    bool runSeeds = true;
    for (uint64_t round = 0; Clock::now() < end; ++round) {
        if (inChild(log, [&] { fuzz(options.seed * 1000003 + round, end, runSeeds); })) break;
        const std::string_view input(shared->data, shared->size);
        const fs::path saved = options.out / "failures" / hashOf(input);
        writeFile(saved, input);
        std::string failure = failureIn(log);
        if (failure == "unknown" && !inNewProcess(saved, log)) failure = failureIn(log);
        // An input that is already known to be interesting must not kill every new child as well
        fs::remove(options.out / "corpus" / hashOf(input));
        for (const auto& seed : seeds) if (seed == input) runSeeds = false;
        if (++failures[failure] > EXAMPLES_PER_FAILURE) { fs::remove(saved); continue; }
        fs::rename(log, saved.string() + ".log");
        std::printf("%s\n  %s\n", failure.c_str(), saved.c_str());
        std::fflush(stdout);
    }
    const double seconds = std::chrono::duration<double>(Clock::now() - start).count();
    std::printf("%llu inputs in %.0f s, %zu branches, %zu kinds of failure\n",
                static_cast<unsigned long long>(shared->runs), seconds, shared->branches, failures.size());
    for (const auto& [failure, count] : failures) std::printf("%6d x %s\n", count, failure.c_str());
    return failures.empty() ? 0 : 1;
}

int minimize() {
    Input best = readFile(options.minimize);
    const fs::path log = options.minimize.string() + ".log.tmp", attempt = options.minimize.string() + ".tmp";
    auto failure = [&](const Input& input) -> std::string {
        writeFile(attempt, input);
        return inNewProcess(attempt, log) ? "" : failureIn(log);
    };
    const std::string wanted = failure(best);
    if (wanted.empty()) { std::printf("This input doesn't fail\n"); return 1; }
    const auto end = Clock::now() + std::chrono::seconds(options.seconds);
    for (size_t chunk = std::max<size_t>(1, best.size() / 2);; chunk = std::max<size_t>(1, chunk / 2)) {
        bool shrunk = false;
        for (size_t at = 0; at < best.size() && Clock::now() < end;) {
            Input smaller = best;
            smaller.erase(at, chunk);
            if (failure(smaller) == wanted) { best = std::move(smaller); shrunk = true; }
            else at += chunk;
        }
        if (Clock::now() >= end || (chunk == 1 && !shrunk)) break;
    }
    fs::remove(log);
    fs::remove(attempt);
    writeFile(options.minimize.string() + ".min", best);
    std::printf("%s\n  %zu bytes\n", wanted.c_str(), best.size());
    return 0;
}

} // namespace

extern "C" void __sanitizer_cov_8bit_counters_init(uint8_t* begin, uint8_t* end) {
    if (begin == end) return;
    for (auto r : regions()) if (r.begin == begin) return;
    regions().push_back({begin, end});
}

int main(int argc, char** argv) {
    options.program = argv[0];
    for (int i = 1; i < argc; ++i) {
        const std::string argument = argv[i];
        const auto equals = argument.find('=');
        const std::string name = argument.substr(0, equals), value = equals == std::string::npos ? "" : argument.substr(equals + 1);
        if (!argument.starts_with('-')) options.paths.emplace_back(argument);
        else if (name == "-seconds") options.seconds = std::stoi(value);
        else if (name == "-timeout") options.timeout = std::stoi(value);
        else if (name == "-memory") options.memoryMb = std::stoul(value);
        else if (name == "-longest") options.longest = std::min<size_t>(std::stoul(value), LONGEST_INPUT);
        else if (name == "-seed") options.seed = std::stoull(value);
        else if (name == "-out") options.out = value;
        else if (name == "-minimize") options.minimize = value;
        else { std::fprintf(stderr, "Unknown option %s\n", argv[i]); return 2; }
    }
    shared = static_cast<Shared*>(mmap(nullptr, sizeof(Shared), PROT_READ | PROT_WRITE, MAP_SHARED | MAP_ANON, -1, 0));
    if (shared == MAP_FAILED) { std::perror("mmap"); return 2; }

    if (!options.minimize.empty()) return minimize();
    if (!options.out.empty()) return fuzzAll();
    startLimits();
    for (const auto& file : options.paths) {
        std::fprintf(stderr, "%s\n", file.c_str());
        runOnce(readFile(file));
    }
    return 0;
}
