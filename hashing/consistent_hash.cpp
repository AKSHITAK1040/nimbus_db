#include "distributed_kv/consistent_hash.h"

#include <algorithm>
#include <chrono>
#include <functional>
#include <mutex>

namespace distributedkv {

ConsistentHashRing::ConsistentHashRing(std::size_t virtual_nodes)
    : virtual_nodes_(virtual_nodes) {}

void ConsistentHashRing::add_node(const NodeInfo& node) {
  std::unique_lock lock(mutex_);
  nodes_.erase(node.endpoint.id);
  for (auto it = ring_.begin(); it != ring_.end();) {
    if (it->second == node.endpoint.id) {
      it = ring_.erase(it);
    } else {
      ++it;
    }
  }
  nodes_[node.endpoint.id] = node;
  for (std::size_t i = 0; i < virtual_nodes_; ++i) {
    const auto vnode_key = node.endpoint.id + "#" + std::to_string(i);
    ring_[hash(vnode_key)] = node.endpoint.id;
  }
}

void ConsistentHashRing::remove_node(const NodeId& node_id) {
  std::unique_lock lock(mutex_);
  nodes_.erase(node_id);
  for (auto it = ring_.begin(); it != ring_.end();) {
    if (it->second == node_id) {
      it = ring_.erase(it);
    } else {
      ++it;
    }
  }
}

void ConsistentHashRing::set_health(const NodeId& node_id, bool healthy) {
  std::unique_lock lock(mutex_);
  auto it = nodes_.find(node_id);
  if (it != nodes_.end()) {
    it->second.healthy = healthy;
    it->second.last_heartbeat = std::chrono::system_clock::now();
  }
}

std::vector<NodeInfo> ConsistentHashRing::all_nodes() const {
  std::shared_lock lock(mutex_);
  std::vector<NodeInfo> nodes;
  nodes.reserve(nodes_.size());
  for (const auto& [_, node] : nodes_) {
    nodes.push_back(node);
  }
  return nodes;
}

std::vector<NodeInfo> ConsistentHashRing::pick_replicas(const std::string& key,
                                                        std::size_t count) const {
  std::shared_lock lock(mutex_);
  std::vector<NodeInfo> replicas;
  if (ring_.empty() || nodes_.empty() || count == 0) {
    return replicas;
  }

  const auto start = ring_.lower_bound(hash(key));
  auto it = start == ring_.end() ? ring_.begin() : start;
  std::unordered_map<NodeId, bool> seen;

  while (replicas.size() < count && seen.size() < nodes_.size()) {
    const auto& node_id = it->second;
    if (seen.find(node_id) == seen.end()) {
      auto node_it = nodes_.find(node_id);
      if (node_it != nodes_.end() && node_it->second.healthy) {
        seen.emplace(node_id, true);
        replicas.push_back(node_it->second);
      }
    }

    ++it;
    if (it == ring_.end()) {
      it = ring_.begin();
    }
    if (it == start) {
      break;
    }
  }

  return replicas;
}

std::optional<NodeInfo> ConsistentHashRing::pick_primary(const std::string& key) const {
  auto replicas = pick_replicas(key, 1);
  if (replicas.empty()) {
    return std::nullopt;
  }
  return replicas.front();
}

std::uint64_t ConsistentHashRing::hash(std::string_view value) const {
  return static_cast<std::uint64_t>(std::hash<std::string_view>{}(value));
}

}  // namespace distributedkv
