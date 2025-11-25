#include "FakedScoresRule.h"
#include <sstream>




void ExecuteScoreRule(
    const std::vector<FakePlayer>& players,
    const Scores& rule,
    GameOutput& out)
{
    out.publicLines.push_back("=== SCOREBOARD ===");

    for (const auto& p : players)
    {
        std::ostringstream oss;
        oss << p.name << ": ";

        for (const auto& key : rule.keys)
        {
            auto it = p.attrs.find(key);
            if (it != p.attrs.end()) {
                oss << key << "=" << it->second << " ";
            } else {
                oss << key << "=<missing> ";
            }
        }

        out.publicLines.push_back(oss.str());
    }

    out.publicLines.push_back("===================");
}
