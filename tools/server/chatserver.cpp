/////////////////////////////////////////////////////////////////////////////
//                         Single Threaded Networking
//
// This file is distributed under the MIT License. See the LICENSE file
// for details.
/////////////////////////////////////////////////////////////////////////////

#include "CommandRouter.h"
#include "GameEngineManager.h"
#include "Lobby.h"
#include "Server.h"
#include "ServerConfig.h"
#include "TimeStamp.h"
#include "WebCommands.h"

#include <arpa/inet.h>
#include <chrono>
#include <fstream>
#include <ifaddrs.h>
#include <iostream>
#include <iterator>
#include <net/if.h>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

using networking::Connection;
using networking::Message;
using networking::Server;

namespace {

// Short enough that nobody notices it, long enough that an idle server does almost nothing
constexpr auto TIME_BETWEEN_UPDATES = std::chrono::milliseconds(20);

std::string
readPage(const std::filesystem::path& file) {
  std::ifstream infile{file};
  if (!infile) {
    throw std::runtime_error("Unable to open HTML index file: " + file.string());
  }
  return std::string{std::istreambuf_iterator<char>(infile),
                     std::istreambuf_iterator<char>()};
}

// Where other devices on the same network can reach this computer
std::vector<std::string>
localAddresses(unsigned short port) {
  std::vector<std::string> addresses;
  ifaddrs* interfaces = nullptr;
  if (getifaddrs(&interfaces) != 0) {
    return addresses;
  }
  for (auto* i = interfaces; i != nullptr; i = i->ifa_next) {
    if (i->ifa_addr == nullptr || i->ifa_addr->sa_family != AF_INET
        || (i->ifa_flags & IFF_LOOPBACK) != 0 || (i->ifa_flags & IFF_UP) == 0) {
      continue;
    }
    char text[INET_ADDRSTRLEN];
    const auto* address = reinterpret_cast<sockaddr_in*>(i->ifa_addr);
    if (inet_ntop(AF_INET, &address->sin_addr, text, sizeof(text)) != nullptr) {
      addresses.push_back("http://" + std::string(text) + ":" + std::to_string(port));
    }
  }
  freeifaddrs(interfaces);
  return addresses;
}

ServerConfig
readArguments(int argc, char* argv[]) {
  if (argc == 2) {
    return readServerConfig(argv[1]);
  }
  ServerConfig config;
  const int port = std::stoi(argv[1]);
  if (port < 1 || port > 65535) {
    throw std::runtime_error("The port should be from 1 to 65535");
  }
  config.port = static_cast<unsigned short>(port);
  config.page = argv[2];
  config.gamesFolder = std::filesystem::absolute(argv[0]).parent_path() / "resources" / "specs";
  return config;
}

void
run(const ServerConfig& config) {
  GameCatalog catalog;
  catalog.load(config.gamesFolder, config.gameFiles);
  for (const auto& problem : catalog.problems()) {
    std::cerr << "Skipped a game. " << problem << "\n";
  }
  std::cout << "Games:\n";
  for (const auto& game : catalog.games()) {
    std::cout << "  " << game.spec->name << " (" << game.file << ")\n";
  }

  const auto addresses = localAddresses(config.port);
  Lobby lobby;
  GameEngineManager gem{std::move(catalog)};
  CommandRouter router{lobby, gem};
  WebCommands web{lobby, gem, addresses};
  lobby.setGameEngineManager(&gem);
  lobby.setCommandRouter(&router);
  lobby.setWebCommands(&web);

  Server server{config.port, readPage(config.page),
    [&lobby] (Connection c) { lobby.onConnect(c); },
    [&lobby] (Connection c) { lobby.onDisconnect(c); }};

  std::cout << "Open http://localhost:" << config.port << " on this computer.\n";
  for (const auto& address : addresses) {
    std::cout << "On the same network, open " << address << "\n";
  }
  std::cout << std::flush;

  while (true) {
    // A problem with one connection or message shouldn't end everybody's games
    try {
      server.update();
      for (const auto& message : server.receive()) {
        lobby.onMessage(message.connection, message.text);
      }
      gem.update(GameClock::now());
    } catch (const std::exception& e) {
      std::cerr << TimeStamp() << " Error: " << e.what() << "\n";
    }
    std::deque<Message> outgoing;
    lobby.exportPendingMessages(outgoing);
    server.send(outgoing);
    std::this_thread::sleep_for(TIME_BETWEEN_UPDATES);
  }
}

}

int
main(int argc, char* argv[]) {
  if (argc < 2 || argc > 3) {
    std::cerr << "Usage:\n"
              << "  " << argv[0] << " <config.json>\n"
              << "  " << argv[0] << " <port> <html page>\n"
              << "  e.g. " << argv[0] << " server.json\n";
    return 1;
  }
  try {
    run(readArguments(argc, argv));
  } catch (const std::exception& e) {
    std::cerr << e.what() << "\n";
    return 1;
  }
  return 0;
}
