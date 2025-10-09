# 373-25-boxty Lobby & GameSession 

Update 2:
Adopted a new file structure.
Implemented GameSession creation, joining, leaving, and closing via commands. It also separated the chat session and served as a placeholder for running games.

Update 1:
Implemented the main game lobby, including username setup upon entry, broadcasting user join/leave events, displaying online users, basic command presets, and chat functionality.

Compile and run:

1. Create a new directory for building.

        mkdir build

2. Change into the new directory.

        cd build

3. Run CMake in build directory.

        cmake ../373-25-boxty/

4. Run make inside the build directory:

        make

5. Run server:

        bin/chatserver 8080 ../373-25-boxty/webchat.html

6. Access server on browser:

        localhost:8080
