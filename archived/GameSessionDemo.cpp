#include "lib/include/GameSession.h"

int main() {
    GameSpec spec;
    GameSession session("session1", spec);

    Player alice("Alice", "uid1");
    Player bob("Bob", "uid2");

    session.assignHost(alice);
    session.addPlayer(alice);
    session.addPlayer(bob);

    session.handleCommand("/get inviteCode");
    session.handleCommand("/join ABCD1234");

    session.startSession();
    session.removePlayer("Bob");
    session.endSession();

    return 0;
}