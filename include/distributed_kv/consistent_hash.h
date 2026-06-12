#pragma once

#include "distributed_kv/types.h"

#include <map>
#include <mutex>
#include <optional>
#include <shared_mutex>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace distributedkv {

class ConsistentHashRing {
 public:
  explicit ConsistentHashRing(std::size_t virtual_nodes = 64);

  void add_node(const NodeInfo& node);
  void remove_node(const NodeId& node_id);
  void set_health(const NodeId& node_id, bool healthy);

  [[nodiscard]] std::vector<NodeInfo> all_nodes() const;
  [[nodiscard]] std::vector<NodeInfo> pick_replicas(const std::string& key,
                                                    std::size_t count) const;
  [[nodiscard]] std::optional<NodeInfo> pick_primary(
      const std::string& key) const;

 private:
  [[nodiscard]] std::uint64_t hash(std::string_view value) const;

  std::size_t virtual_nodes_;
  mutable std::shared_mutex mutex_;
  std::map<std::uint64_t, NodeId> ring_;
  std::unordered_map<NodeId, NodeInfo> nodes_;
};

}  // namespace distributedkv
