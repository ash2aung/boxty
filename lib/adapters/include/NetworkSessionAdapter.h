#pragma once

#include "../../core/include/GameEngine.h"   
#include "../../adapters/include/Server.h"
#include "../../core/include/User.h"
#include <unordered_map>
#include <functional>
#include <optional>
#include <vector>
#include <string>

namespace networking {
  struct Connection;
  struct ConnectionHash;
}

namespace game {

// The single, canonical session adapter interface used by GameEngine.
class ISessionAdapter {
public:
  virtual ~ISessionAdapter() = default;

  virtual bool start() = 0;
  virtual void stop() = 0;

  virtual std::vector<std::string> players() const = 0;

  virtual void messageAll(const std::string&) = 0;
  virtual void messageTo(const std::string&, const std::string&) = 0;

  // GameEngine will call this to prompt players.
  virtual void requestInput(const InputRequest& req) = 0;

  // GameEngine registers a callback to receive (player,text) inputs.
  virtual void onInput(std::function<void(const std::string&, const std::string&)> cb) = 0;
};

} 
// Concrete adapter that bridges to our networking/lobby layer.
class NetworkSessionAdapter : public game::ISessionAdapter {
public:
  NetworkSessionAdapter(
      std::function<void(networking::Connection, const std::string&)> addMessageFn,
      std::function<void(const std::string&)> broadcastFn,
      std::function<std::optional<std::string>(networking::Connection)> getNameFn,
      std::unordered_map<networking::Connection, User, networking::ConnectionHash>* namedUsers
  );

  bool start() override;
  void stop() override;

  std::vector<std::string> players() const override;
  void messageAll(const std::string&) override;
  void messageTo(const std::string&, const std::string&) override;

  void requestInput(const game::InputRequest& req) override;

  void onInput(std::function<void(const std::string&, const std::string&)> cb) override;

  // Optionally used by lobby to feed user text into the engine:
  void recordInput(const std::string& player, const std::string& text);

private:
  std::function<void(networking::Connection, const std::string&)> addPendingMessage_;
  std::function<void(const std::string&)> broadcastToLobby_;
  std::function<std::optional<std::string>(networking::Connection)> getUserName_;
  std::unordered_map<networking::Connection, User, networking::ConnectionHash>* namedUsers_{};

  // Latest text per player (simple buffer)
  std::unordered_map<std::string, std::string> latestInputs_;

  // Engine’s input callback (set by GameEngine)
  std::function<void(const std::string&, const std::string&)> onInputCb_;
};
