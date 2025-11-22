/////////////////////////////////////////////////////////////////////////////
//                         Single Threaded Networking
//
// This file is distributed under the MIT License. See the LICENSE file
// for details.
/////////////////////////////////////////////////////////////////////////////

#include "Server.h"
#include "TimeStamp.h"
#include "IOManager.h"

#include <algorithm>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <unistd.h>
#include <vector>
#include <cstdio>

using networking::Server;
using networking::Connection;
using networking::Message;

Lobby lobby;
GameEngineManager gem;
CommandRouter router(lobby, gem);
std::vector<Connection> clients;

void
onConnect(Connection c) {
//  io_.onConnect(c);
  lobby.onConnect(c);
  TIMESTAMP_OUT("New connection found: " << c.id); // server side output
  clients.push_back(c);
}

void
onDisconnect(Connection c) {
  TIMESTAMP_OUT("Connection lost: " << c.id); // server side output
  auto eraseBegin = std::remove(std::begin(clients), std::end(clients), c);
  clients.erase(eraseBegin, std::end(clients));
//  io_.onDisconnect(c);
  lobby.onDisconnect(c);
}

struct MessageResult {
  std::string result;
  bool shouldShutdown;
};

MessageResult
processMessages(Server& server, const std::deque<Message>& incoming) {
  std::ostringstream result;
  bool quit = false;
  for (const auto& message : incoming) {
  lobby.onMessage(message.connection, message.text);
//   io_.onMessage(message.connection, message.text);
  }
  return MessageResult{result.str(), quit};
}

std::deque<Message>
buildOutgoing(const std::string& log) {
  std::deque<Message> outgoing;
  for (auto client : clients) {
    outgoing.push_back({client, log});
  }
  return outgoing;
}

std::string
getHTTPMessage(const char* htmlLocation) {
  if (access(htmlLocation, R_OK ) != -1) {
    std::ifstream infile{htmlLocation};
    return std::string{std::istreambuf_iterator<char>(infile),
                       std::istreambuf_iterator<char>()};
  }
  std::cerr << "Unable to open HTML index file:\n"
            << htmlLocation << "\n";
  std::exit(-1);
}

int
main(int argc, char* argv[]) {
  if (argc < 3) {
    std::cerr << "Usage:\n  " << argv[0] << " <port> <html response>\n"
              << "  e.g. " << argv[0] << " 4002 ./webchat.html\n";
    return 1;
  }
  const unsigned short port = std::stoi(argv[1]);
  Server server{port, getHTTPMessage(argv[2]), onConnect, onDisconnect};
  lobby.setCommandRouter(&router);
  lobby.setGameEngineManager(&gem);
  gem.setCommandRouter(&router);
  lobby.bindGemCallbacks();
  while (true) {
    bool errorWhileUpdating = false;
    try {
      server.update();
    } catch (std::exception& e) {
      std::cerr << "Exception from Server update:\n"
                << " " << e.what() << "\n\n";
      errorWhileUpdating = true;
    }
    const auto incoming = server.receive();
    const auto [log, shouldQuit] = processMessages(server, incoming);
    auto outgoing = buildOutgoing(log);
    lobby.exportPendingMessages(outgoing); // Lobby.cpp
//    io_.exportPendingMessages(outgoing);
    server.send(outgoing);
    if (shouldQuit || errorWhileUpdating) {
      break;
    }
    sleep(1);
  }
  return 0;
}
