#include "Specification.h"

Specification::Specification(std::string n, std::pair<int, int> &players_rng, std::pair<int, int> &rounds_rng)
{
    name = n;
    players_range = players_rng;
    rounds_range = rounds_rng;

    rules["beats"] = [&](GameState &state)
    {
        for (std::string &p1 : state.players)
        {
            for (std::string &p2 : state.players)
            {
                if (p1 != p2)
                {
                    if (weapons[state.scoretable[p1].choice].losingWeapon == state.scoretable[p2].choice)
                    {
                        state.scoretable[p1].wins++;
                        std::cout << p1 << " beats " << p1 << " with " << state.scoretable[p1].choice << std::endl;
                    }
                    else if (weapons[state.scoretable[p2].choice].losingWeapon == state.scoretable[p1].choice)
                    {
                        state.scoretable[p2].wins++;
                        std::cout << p2 << " beats " << p1 << " with " << state.scoretable[p1].choice << std::endl;
                    }
                    else
                    {
                        std::cout << "It was a tie!" << std::endl;
                    }
                }
            }
        }
    };

    rules["checkwinner"] = [&](GameState &state)
    {
        int max = -1;
        std::string winner = "";
        for (std::string &p : state.players)
        {
            if (state.scoretable[p].wins > max)
            {
                winner = p;
                max = state.scoretable[p].wins;
            }
            else if (state.scoretable[p].wins == max)
                winner = "";
        };
        state.winner = winner;
        if (winner != "")
            std::cout << "The winner is: " << winner << std::endl;
    };

    weapons["Rock"] = WeaponBeat("Scissors", "");
    weapons["Scissors"] = WeaponBeat("Paper", "");
    weapons["Paper"] = WeaponBeat("Rock", "");
};