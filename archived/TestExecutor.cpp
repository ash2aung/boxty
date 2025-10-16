// code by Drishty/dda74
#include "Executor.h"
#include <iostream>

int main() {
    // game specification (from Eshan’s struct)
    std::pair<int,int> playerRange = {2, 4};
    std::pair<int,int> roundRange = {1, 3};

    GameSpecification spec("Rock, Paper, Scissors", playerRange, roundRange);
    spec.audience = false;

    // Define weapons and what they beat
    spec.weapons = {
        {"Rock",     {"Scissors", "Rock crushes Scissors"}},
        {"Paper",    {"Rock", "Paper covers Rock"}},
        {"Scissors", {"Paper", "Scissors cut Paper"}}
    };

    // Define rules (lambda functions operating on GameState)
    spec.rules["beats"] = [](GameState& state) {
        // Sample rule logic — placeholder for testing
        std::cout << "[Rule] Applying 'beats' logic...\n";
    
    };

    spec.rules["checkwinner"] = [](GameState& state) {
        std::cout << "[Rule] Checking winner...\n";
        // Example placeholder: pick random winner
        if (!state.players.empty())
            state.winner = state.players.front();
    };

    // Create executor (game engine)
    Executor ex(spec);

  
    networking::Connection player1{1};
    networking::Connection player2{2};

    ex.onConnect(player1);
    ex.onConnect(player2);

    //  player input
    ex.onMessage(player1, "Rock");
    ex.onMessage(player2, "Scissors");

    // Run the game
    ex.run();

    // Export and display results
    std::deque<networking::Message> outbox;
    ex.exportPendingMessages(outbox);

    std::cout << "\n--- Outbox Messages ---\n";
    for (const auto& msg : outbox) {
        std::cout << "To " << msg.connection.id << ": " << msg.text << "\n";
    }
}
