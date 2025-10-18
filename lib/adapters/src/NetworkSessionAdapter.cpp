#include "NetworkSessionAdapter.h"
#include <iostream>

using game::InputRequest;

NetworkSessionAdapter::NetworkSessionAdapter(
    std::function<void(networking::Connection, const std::string&)> addMessageFn,
    std::function<void(const std::string&)> broadcastFn,
    std::function<std::optional<std::string>(networking::Connection)> getNameFn,
    std::unordered_map<networking::Connection, User, networking::ConnectionHash>* namedUsers
)
  : addPendingMessage_(std::move(addMessageFn)),
    broadcastToLobby_(std::move(broadcastFn)),
    getUserName_(std::move(getNameFn)),
    namedUsers_(namedUsers) {}

bool NetworkSessionAdapter::start() {
  std::cout << "[Adapter] Game session started.\n";
  return true;
}

void NetworkSessionAdapter::stop() {
  std::cout << "[Adapter] Game session stopped.\n";
}

std::vector<std::string> NetworkSessionAdapter::players() const {
  std::vector<std::string> result;
  if (!namedUsers_) return result;
  for (const auto& [_, user] : *namedUsers_) {
    result.push_back(user.getName());
  }
  return result;
}

void NetworkSessionAdapter::messageAll(const std::string& text) {
  if (!namedUsers_ || !addPendingMessage_) return;
  for (const auto& [conn, _] : *namedUsers_) {
    addPendingMessage_(conn, text);
  }
}

void NetworkSessionAdapter::messageTo(const std::string& target, const std::string& text) {
  if (!namedUsers_ || !addPendingMessage_) return;
  for (const auto& [conn, user] : *namedUsers_) {
    if (user.getName() == target) {
      addPendingMessage_(conn, text);
      break;
    }
  }
}

void NetworkSessionAdapter::requestInput(const InputRequest& req) {
  if (!namedUsers_ || !addPendingMessage_) return;

  std::string prompt = "[REQUEST] " + req.prompt;
  if (req.audience.empty()) {
    // broadcast prompt
    messageAll(prompt);
  } else {
    for (const auto& name : req.audience) {
      messageTo(name, prompt);
    }
  }
}

void NetworkSessionAdapter::onInput(std::function<void(const std::string&, const std::string&)> cb) {
  onInputCb_ = std::move(cb);
}

void NetworkSessionAdapter::recordInput(const std::string& player, const std::string& text) {
  latestInputs_[player] = text;
  if (onInputCb_) onInputCb_(player, text);
}
