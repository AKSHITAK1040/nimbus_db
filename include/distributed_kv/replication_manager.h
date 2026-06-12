#pragma once

#include "distributed_kv/consistent_hash.h"
#include "distributed_kv/node_client.h"

#include <optional>
#include <unordered_map>
#include <vector>

namespace distributedkv {

class ReplicationManager {
 public:
  ReplicationManager(std::size_t replication_factor = 3,
                     std::size_t read_quorum = 2,
                     std::size_t write_quorum = 2);

  OperationStatus put(const std::string& key, const std::string& value,
                      const ConsistentHashRing& ring,
                      const std::unordered_map<NodeId, NodeClientPtr>& clients);

  GetResult get(const std::string& key, const ConsistentHashRing& ring,
                const std::unordered_map<NodeId, NodeClientPtr>& clients);

  OperationStatus erase(const std::string& key, const ConsistentHashRing& ring,
                        const std::unordered_map<NodeId, NodeClientPtr>& clients);

 private:
  std::vector<NodeInfo> select_replicas(const std::string& key,
                                        const ConsistentHashRing& ring) const;

  std::size_t replication_factor_;
  std::size_t read_quorum_;
  std::size_t write_quorum_;
};

}  // namespace distributedkv
