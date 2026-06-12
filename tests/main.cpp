#include "distributed_kv/cluster_manager.h"
#include "distributed_kv/consistent_hash.h"
#include "distributed_kv/replication_manager.h"
#include "distributed_kv/storage_engine.h"

#include <cassert>
#include <filesystem>
#include <iostream>
#include <memory>
#include <random>
#include <string>
#include <unordered_map>

namespace {

struct MockNodeClient final : distributedkv::NodeClient {
  distributedkv::StorageEngine storage;
  bool healthy = true;

  explicit MockNodeClient(const std::filesystem::path& wal)
      : storage(wal) {}

  distributedkv::OperationStatus put(const std::string& key,
                                     const std::string& value) override {
    if (!healthy) return distributedkv::OperationStatus::Unavailable("down");
    return storage.put(key, value);
  }

  distributedkv::GetResult get(const std::string& key) override {
    if (!healthy) return {distributedkv::OperationStatus::Unavailable("down"), std::nullopt};
    auto value = storage.get(key);
    if (!value) return {distributedkv::OperationStatus::NotFound("missing"), std::nullopt};
    return {distributedkv::OperationStatus::Ok(), value};
  }

  distributedkv::OperationStatus erase(const std::string& key) override {
    if (!healthy) return distributedkv::OperationStatus::Unavailable("down");
    return storage.erase(key);
  }

  distributedkv::OperationStatus ping() override {
    return healthy ? distributedkv::OperationStatus::Ok()
                   : distributedkv::OperationStatus::Unavailable("down");
  }

  std::unordered_map<std::string, std::string> dump_all() override {
    if (!healthy) return {};
    return storage.snapshot();
  }
};

std::filesystem::path temp_file(const std::string& name) {
  auto base = std::filesystem::temp_directory_path() / "distributedkv-tests";
  std::filesystem::create_directories(base);
  return base / name;
}

void test_wal_and_storage() {
  auto wal = temp_file("storage.wal");
  auto snapshot = temp_file("storage.snapshot");
  std::filesystem::remove(wal);
  std::filesystem::remove(snapshot);

  distributedkv::StorageEngine storage(wal, snapshot);
  assert(storage.put("alpha", "1").ok());
  assert(storage.put("beta", "2").ok());
  assert(storage.get("alpha").value() == "1");
  assert(storage.erase("beta").ok());
  assert(!storage.get("beta").has_value());
  assert(storage.write_snapshot().ok());

  distributedkv::StorageEngine reloaded(wal, snapshot);
  assert(reloaded.load().ok());
  assert(reloaded.get("alpha").value() == "1");
  assert(!reloaded.get("beta").has_value());
}

void test_consistent_hash() {
  distributedkv::ConsistentHashRing ring(8);
  distributedkv::NodeInfo a;
  a.endpoint.id = "a";
  distributedkv::NodeInfo b;
  b.endpoint.id = "b";
  distributedkv::NodeInfo c;
  c.endpoint.id = "c";
  ring.add_node(a);
  ring.add_node(b);
  ring.add_node(c);

  auto replicas = ring.pick_replicas("hello", 3);
  assert(!replicas.empty());
  assert(replicas.size() <= 3);
}

void test_replication_and_quorum() {
  distributedkv::ConsistentHashRing ring(16);
  std::unordered_map<distributedkv::NodeId, distributedkv::NodeClientPtr> clients;

  distributedkv::NodeInfo a;
  a.endpoint.id = "a";
  distributedkv::NodeInfo b;
  b.endpoint.id = "b";
  distributedkv::NodeInfo c;
  c.endpoint.id = "c";
  ring.add_node(a);
  ring.add_node(b);
  ring.add_node(c);

  auto client_a = std::make_shared<MockNodeClient>(temp_file("a.wal"));
  auto client_b = std::make_shared<MockNodeClient>(temp_file("b.wal"));
  auto client_c = std::make_shared<MockNodeClient>(temp_file("c.wal"));
  clients["a"] = client_a;
  clients["b"] = client_b;
  clients["c"] = client_c;

  distributedkv::ReplicationManager repl;
  assert(repl.put("k", "v", ring, clients).ok());
  auto result = repl.get("k", ring, clients);
  assert(result.status.ok());
  assert(result.value.value() == "v");

  client_b->healthy = false;
  auto status = repl.put("k2", "v2", ring, clients);
  assert(status.ok());
}

void test_recovery() {
  distributedkv::ConsistentHashRing ring(16);
  distributedkv::NodeInfo a;
  a.endpoint.id = "a";
  distributedkv::NodeInfo b;
  b.endpoint.id = "b";
  distributedkv::NodeInfo c;
  c.endpoint.id = "c";
  ring.add_node(a);
  ring.add_node(b);
  ring.add_node(c);

  auto client_a = std::make_shared<MockNodeClient>(temp_file("ra.wal"));
  auto client_b = std::make_shared<MockNodeClient>(temp_file("rb.wal"));
  auto client_c = std::make_shared<MockNodeClient>(temp_file("rc.wal"));
  assert(client_a->put("shared", "value").ok());
  assert(client_b->put("shared", "value").ok());
  assert(client_c->put("shared", "value").ok());
  client_c->healthy = true;

  std::unordered_map<distributedkv::NodeId, distributedkv::NodeClientPtr> clients{
      {"a", client_a}, {"b", client_b}, {"c", client_c}};

  distributedkv::RecoveryManager recovery;
  auto status = recovery.recover_node("c", ring, clients);
  assert(status.ok());
}

void test_cluster_manager() {
  distributedkv::ClusterManager cluster;
  auto a = distributedkv::NodeInfo{};
  a.endpoint.id = "a";
  auto b = distributedkv::NodeInfo{};
  b.endpoint.id = "b";
  auto c = distributedkv::NodeInfo{};
  c.endpoint.id = "c";
  cluster.register_node(a, std::make_shared<MockNodeClient>(temp_file("ca.wal")));
  cluster.register_node(b, std::make_shared<MockNodeClient>(temp_file("cb.wal")));
  cluster.register_node(c, std::make_shared<MockNodeClient>(temp_file("cc.wal")));

  assert(cluster.put("x", "y").ok());
  auto result = cluster.get("x");
  assert(result.status.ok());
}

}  // namespace

int main() {
  test_wal_and_storage();
  test_consistent_hash();
  test_replication_and_quorum();
  test_recovery();
  test_cluster_manager();
  std::cout << "all tests passed\n";
  return 0;
}
