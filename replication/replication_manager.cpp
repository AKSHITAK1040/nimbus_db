#include "distributed_kv/replication_manager.h"

#include <future>

namespace distributedkv {

ReplicationManager::ReplicationManager(std::size_t replication_factor,
                                       std::size_t read_quorum,
                                       std::size_t write_quorum)
    : replication_factor_(replication_factor),
      read_quorum_(read_quorum),
      write_quorum_(write_quorum) {}

std::vector<NodeInfo> ReplicationManager::select_replicas(
    const std::string& key, const ConsistentHashRing& ring) const {
  return ring.pick_replicas(key, replication_factor_);
}

OperationStatus ReplicationManager::put(
    const std::string& key, const std::string& value, const ConsistentHashRing& ring,
    const std::unordered_map<NodeId, NodeClientPtr>& clients) {
  const auto replicas = select_replicas(key, ring);
  if (replicas.empty()) {
    return OperationStatus::Unavailable("no replicas available");
  }

  std::vector<std::future<OperationStatus>> futures;
  futures.reserve(replicas.size());
  for (const auto& replica : replicas) {
    auto it = clients.find(replica.endpoint.id);
    if (it == clients.end()) {
      continue;
    }
    futures.push_back(std::async(std::launch::async, [client = it->second, key, value] {
      return client->put(key, value);
    }));
  }

  std::size_t successes = 0;
  std::string last_error;
  for (auto& future : futures) {
    auto status = future.get();
    if (status.ok()) {
      ++successes;
    } else {
      last_error = status.message;
    }
  }

  if (successes < write_quorum_) {
    return OperationStatus::FailedPrecondition(
        last_error.empty() ? "write quorum not reached" : last_error);
  }
  return OperationStatus::Ok();
}

GetResult ReplicationManager::get(
    const std::string& key, const ConsistentHashRing& ring,
    const std::unordered_map<NodeId, NodeClientPtr>& clients) {
  const auto replicas = select_replicas(key, ring);
  if (replicas.empty()) {
    return {OperationStatus::Unavailable("no replicas available"), std::nullopt};
  }

  std::size_t successful_responses = 0;
  std::string last_error;
  std::optional<std::string> found_value;
  for (const auto& replica : replicas) {
    auto it = clients.find(replica.endpoint.id);
    if (it == clients.end()) {
      continue;
    }
    auto result = it->second->get(key);
    if (result.status.ok()) {
      ++successful_responses;
      if (result.value.has_value()) {
        found_value = result.value;
      }
    } else {
      last_error = result.status.message;
    }
    if (successful_responses >= read_quorum_ && found_value.has_value()) {
      return {OperationStatus::Ok(), found_value};
    }
  }

  if (successful_responses < read_quorum_) {
    return {OperationStatus::Unavailable(
                last_error.empty() ? "read quorum not reached" : last_error),
            std::nullopt};
  }

  if (found_value.has_value()) {
    return {OperationStatus::Ok(), found_value};
  }

  return {OperationStatus::NotFound(last_error.empty() ? "key not found" : last_error),
          std::nullopt};
}

OperationStatus ReplicationManager::erase(
    const std::string& key, const ConsistentHashRing& ring,
    const std::unordered_map<NodeId, NodeClientPtr>& clients) {
  const auto replicas = select_replicas(key, ring);
  if (replicas.empty()) {
    return OperationStatus::Unavailable("no replicas available");
  }

  std::vector<std::future<OperationStatus>> futures;
  futures.reserve(replicas.size());
  for (const auto& replica : replicas) {
    auto it = clients.find(replica.endpoint.id);
    if (it == clients.end()) {
      continue;
    }
    futures.push_back(std::async(std::launch::async, [client = it->second, key] {
      return client->erase(key);
    }));
  }

  std::size_t successes = 0;
  std::string last_error;
  for (auto& future : futures) {
    auto status = future.get();
    if (status.ok()) {
      ++successes;
    } else {
      last_error = status.message;
    }
  }

  if (successes < write_quorum_) {
    return OperationStatus::FailedPrecondition(
        last_error.empty() ? "delete quorum not reached" : last_error);
  }
  return OperationStatus::Ok();
}

}  // namespace distributedkv
