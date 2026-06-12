#pragma once

#include "distributed_kv/consistent_hash.h"
#include "distributed_kv/node_client.h"
#include "distributed_kv/recovery_manager.h"
#include "distributed_kv/replication_manager.h"

#include <shared_mutex>
#include <unordered_map>
#include <vector>

namespace distributedkv {

class ClusterManager {
 public:
  ClusterManager(std::size_t replication_factor = 3,
                 std::size_t read_quorum = 2,
                 std::size_t write_quorum = 2);

  void register_node(const NodeInfo& node, NodeClientPtr client);
  void unregister_node(const NodeId& node_id);

  OperationStatus put(const std::string& key, const std::string& value);
  GetResult get(const std::string& key);
  OperationStatus erase(const std::string& key);

  OperationStatus heartbeat_all();
  OperationStatus recover_node(const NodeId& node_id);

  [[nodiscard]] std::vector<NodeInfo> nodes() const;

 private:
  mutable std::shared_mutex mutex_;
  ConsistentHashRing ring_;
  ReplicationManager replication_;
  RecoveryManager recovery_;
  std::unordered_map<NodeId, NodeClientPtr> clients_;
};

}  // namespace distributedkv
