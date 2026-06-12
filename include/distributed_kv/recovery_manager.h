#pragma once

#include "distributed_kv/consistent_hash.h"
#include "distributed_kv/node_client.h"

#include <unordered_map>

namespace distributedkv {

class RecoveryManager {
 public:
  OperationStatus recover_node(
      const NodeId& recovering_node,
      const ConsistentHashRing& ring,
      const std::unordered_map<NodeId, NodeClientPtr>& clients);
};

}  // namespace distributedkv

