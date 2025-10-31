#pragma once
#include <string>
#include <optional>


//This is the base interface for all kinds of player input rules (text, choice, vote, range, etc.
// The GameEngine uses this interface to handle input rules without knowing their specific type.
//Each derived class (InputChoice, InputText, etc.) customizes how the message is built.
struct InputData {
    std::string playerId;
    std::string prompt;
    std::string target;
    std::optional<int> timeout;
};

class HumanInput {
public:
    virtual ~HumanInput() = default;


   // Called when the GameEngine encounters a rule like "input choice" or "input text"
   // Builds and returns a formatted message string that can be sent to the player
    virtual std::string requestInput() const = 0;

    //  Called when the player replies (e.g., chooses an option or types text).
    //  Stores the response internally so it can be accessed later.
    // The GameEngineManager or GameEngine will call this once a player message arrives.
    virtual bool receiveResponse(const std::string& response) = 0;

    // Used by the GameEngine to apply logic after all responses are collected.
    virtual std::optional<std::string> getResponse() const = 0;

protected:
    InputData data_;
};