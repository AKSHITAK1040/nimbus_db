#include "distributed_kv/cluster_manager.h"

#include <chrono>
#include <filesystem>
#include <iostream>
#include <memory>
#include <string>
#include <unordered_map>

namespace {

struct BenchmarkNode final : distributedkv::NodeClient {
  distributedkv::StorageEngine storage;
  explicit BenchmarkNode(const std::filesystem::path& wal) : storage(wal) {}
  distributedkv::OperationStatus put(const std::string& key,
                                     const std::string& value) override {
    return storage.put(key, value);
  }
  distributedkv::GetResult get(const std::string& key) override {
    auto value = storage.get(key);
    if (!value) return {distributedkv::OperationStatus::NotFound("missing"), std::nullopt};
    return {distributedkv::OperationStatus::Ok(), value};
  }
  distributedkv::OperationStatus erase(const std::string& key) override {
    return storage.erase(key);
  }
  distributedkv::OperationStatus ping() override {
    return distributedkv::OperationStatus::Ok();
  }
  std::unordered_map<std::string, std::string> dump_all() override {
    return storage.snapshot();
  }
};

}  // namespace

int main() {
  distributedkv::ClusterManager cluster;
  distributedkv::NodeInfo a;
  a.endpoint.id = "node-a";
  distributedkv::NodeInfo b;
  b.endpoint.id = "node-b";
  distributedkv::NodeInfo c;
  c.endpoint.id = "node-c";
  cluster.register_node(a, std::make_shared<BenchmarkNode>("bench-a.wal"));
  cluster.register_node(b, std::make_shared<BenchmarkNode>("bench-b.wal"));
  cluster.register_node(c, std::make_shared<BenchmarkNode>("bench-c.wal"));

  constexpr int kOps = 5000;
  const auto start = std::chrono::steady_clock::now();
  for (int i = 0; i < kOps; ++i) {
    cluster.put("key-" + std::to_string(i), "value-" + std::to_string(i));
  }
  for (int i = 0; i < kOps; ++i) {
    cluster.get("key-" + std::to_string(i));
  }
  const auto end = std::chrono::steady_clock::now();

  const auto elapsed_ms =
      std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count();
  const double ops_per_sec = (2.0 * kOps) / (elapsed_ms / 1000.0);

  std::cout << "performed " << (2 * kOps) << " operations in " << elapsed_ms
            << " ms\n";
  std::cout << "throughput: " << ops_per_sec << " ops/sec\n";
  return 0;
}
