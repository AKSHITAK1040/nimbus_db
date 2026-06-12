#include "distributed_kv/recovery_manager.h"

namespace distributedkv {

OperationStatus RecoveryManager::recover_node(
    const NodeId& recovering_node, const ConsistentHashRing& ring,
    const std::unordered_map<NodeId, NodeClientPtr>& clients) {
  auto it = clients.find(recovering_node);
  if (it == clients.end()) {
    return OperationStatus::Unavailable("recovering node client is missing");
  }

  const auto all_nodes = ring.all_nodes();
  auto recovered_client = it->second;

  auto current = recovered_client->dump_all();
  std::unordered_map<std::string, std::string> desired;

  for (const auto& peer : all_nodes) {
    if (peer.endpoint.id == recovering_node || !peer.healthy) {
      continue;
    }
    auto peer_it = clients.find(peer.endpoint.id);
    if (peer_it == clients.end()) {
      continue;
    }

    const auto entries = peer_it->second->dump_all();
    for (const auto& [key, value] : entries) {
      const auto replicas = ring.pick_replicas(key, 3);
      bool should_live_here = false;
      for (const auto& replica : replicas) {
        if (replica.endpoint.id == recovering_node) {
          should_live_here = true;
          break;
        }
      }
      if (should_live_here) {
        desired[key] = value;
      }
    }
  }

  std::size_t restored = 0;
  for (const auto& [key, _] : current) {
    if (desired.find(key) == desired.end()) {
      recovered_client->erase(key);
    }
  }

  for (const auto& [key, value] : desired) {
    auto status = recovered_client->put(key, value);
    if (status.ok()) {
      ++restored;
    }
  }

  return OperationStatus::Ok("restored " + std::to_string(restored) + " keys");
}

}  // namespace distributedkv
