#include "FakedScoresRule.h"
#include <sstream>


void ExecuteScoreRule(const std::vector<FakePlayer>& players, const Scores& rule, GameOutput& out) {
    out.publicLines.push_back("=== SCOREBOARD ===");
    for (const auto& p : players) {
        std::ostringstream oss;
        oss << p.name;
        if (p.name.size() < 10) // formatting alignment
            oss << std::string(10 - p.name.size(), ' ');
        for (const auto& key : rule.keys) {
            oss << "   |   " << key << ": ";
            auto it = p.attrs.find(key);
            if (it != p.attrs.end())
                oss << it->second << " ";
            else
                oss << "<missing> ";
        }
        out.publicLines.push_back(oss.str());
    }
    out.publicLines.push_back("===================");
}
