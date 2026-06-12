#pragma once

#include <chrono>
#include <cstdint>
#include <optional>
#include <string>

namespace distributedkv {

using NodeId = std::string;
using Key = std::string;
using Value = std::string;

struct NodeEndpoint {
  NodeId id;
  std::string host = "127.0.0.1";
  std::uint16_t port = 50051;

  [[nodiscard]] std::string address() const {
    return host + ":" + std::to_string(port);
  }
};

struct NodeInfo {
  NodeEndpoint endpoint;
  bool healthy = true;
  std::chrono::system_clock::time_point last_heartbeat =
      std::chrono::system_clock::now();
};

struct KeyValuePair {
  Key key;
  Value value;
};

}  // namespace distributedkv
