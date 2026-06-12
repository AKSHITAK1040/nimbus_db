#pragma once

#include "distributed_kv/status.h"

#include <memory>
#include <optional>
#include <string>
#include <unordered_map>

namespace distributedkv {

struct GetResult {
  OperationStatus status;
  std::optional<std::string> value;
};

class NodeClient {
 public:
  virtual ~NodeClient() = default;

  virtual OperationStatus put(const std::string& key,
                              const std::string& value) = 0;
  virtual GetResult get(const std::string& key) = 0;
  virtual OperationStatus erase(const std::string& key) = 0;
  virtual OperationStatus ping() = 0;
  virtual std::unordered_map<std::string, std::string> dump_all() = 0;
};

using NodeClientPtr = std::shared_ptr<NodeClient>;

}  // namespace distributedkv

