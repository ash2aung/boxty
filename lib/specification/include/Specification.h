#pragma once
#include <cassert>
#include <cstdio>
#include <memory>
#include <string>
#include <fstream>
#include <iostream>
#include <ostream>
#include <map>

struct Score {
    std::string choice;
    int wins = 0;
};
struct WeaponBeat {
    std::string losingWeapon;
    std::string description;
    WeaponBeat(std::string lw, std::string d){
        losingWeapon = "";
        description = "";
    }
};
struct GameState{
    std::map<std::string, Score> scoretable;
    std::vector<std::string> players;
    std::string winner;
};


struct Specification{
    public:
        std::string name;
        std::pair<int,int> players_range;  
        std::pair<int,int> rounds_range;  
        bool audience;
        std::unordered_map<std::string, WeaponBeat> weapons;
        std::vector<std::string> winners;

        std::unordered_map<
            std::string,
            std::function<void(GameState&)>
        > rules; //map to lambda methods that take in game state and enforce rules based off state

        Specification(std::string n, std::pair<int,int>& players_rng,  std::pair<int,int>& rounds_rng);
};
