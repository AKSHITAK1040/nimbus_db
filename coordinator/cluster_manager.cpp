#include "distributed_kv/cluster_manager.h"

#include <mutex>

namespace distributedkv {

ClusterManager::ClusterManager(std::size_t replication_factor,
                               std::size_t read_quorum,
                               std::size_t write_quorum)
    : ring_(64),
      replication_(replication_factor, read_quorum, write_quorum) {}

void ClusterManager::register_node(const NodeInfo& node, NodeClientPtr client) {
  std::unique_lock lock(mutex_);
  clients_[node.endpoint.id] = std::move(client);
  ring_.add_node(node);
}

void ClusterManager::unregister_node(const NodeId& node_id) {
  std::unique_lock lock(mutex_);
  clients_.erase(node_id);
  ring_.remove_node(node_id);
}

OperationStatus ClusterManager::put(const std::string& key, const std::string& value) {
  std::shared_lock lock(mutex_);
  return replication_.put(key, value, ring_, clients_);
}

GetResult ClusterManager::get(const std::string& key) {
  std::shared_lock lock(mutex_);
  return replication_.get(key, ring_, clients_);
}

OperationStatus ClusterManager::erase(const std::string& key) {
  std::shared_lock lock(mutex_);
  return replication_.erase(key, ring_, clients_);
}

OperationStatus ClusterManager::heartbeat_all() {
  std::shared_lock lock(mutex_);
  std::string unhealthy_nodes;
  for (const auto& [node_id, client] : clients_) {
    auto status = client->ping();
    ring_.set_health(node_id, status.ok());
    if (!status.ok()) {
      if (!unhealthy_nodes.empty()) {
        unhealthy_nodes += ", ";
      }
      unhealthy_nodes += node_id;
    }
  }
  if (!unhealthy_nodes.empty()) {
    return OperationStatus::Unavailable("missed heartbeat(s): " + unhealthy_nodes);
  }
  return OperationStatus::Ok();
}

OperationStatus ClusterManager::recover_node(const NodeId& node_id) {
  std::shared_lock lock(mutex_);
  return recovery_.recover_node(node_id, ring_, clients_);
}

std::vector<NodeInfo> ClusterManager::nodes() const {
  std::shared_lock lock(mutex_);
  return ring_.all_nodes();
}

}  // namespace distributedkv
