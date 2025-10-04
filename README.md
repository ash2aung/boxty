# 373-25-boxty

Update 1 2025/10/3

Edited Files:

lib\networking\include\Lobby.h //Added implementation of main lobby

lib\networking\src\Lobby.cpp   //Added implementation of main lobby

lib\networking\CMakeLists.txt  //add_library Lobby.cpp

tools\server\chatserver.cpp    //Apply lobby implementation on the server

Implemented the main game lobby, including username setup upon entry, broadcasting user join/leave events, displaying online users, basic command presets, and chat functionality.

Compile and run:

1. Create a new directory for building.

        mkdir build

2. Change into the new directory.

        cd build

3. Run CMake in build directory.

        cmake ../web-socket-networking/

4. Run make inside the build directory:

        make

5. Run server:

        bin/chatserver 8080 ../web-socket-networking/webchat.html

6. Access server on browser:

        localhost:8080
