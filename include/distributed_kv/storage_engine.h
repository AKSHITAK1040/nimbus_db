#pragma once

#include "distributed_kv/status.h"
#include "distributed_kv/wal.h"

#include <filesystem>
#include <optional>
#include <shared_mutex>
#include <string>
#include <unordered_map>
#include <vector>

namespace distributedkv {

class StorageEngine {
 public:
  explicit StorageEngine(std::filesystem::path wal_path,
                         std::filesystem::path snapshot_path = {});

  OperationStatus load();
  OperationStatus put(const std::string& key, const std::string& value);
  OperationStatus erase(const std::string& key);
  [[nodiscard]] std::optional<std::string> get(const std::string& key) const;

  [[nodiscard]] std::unordered_map<std::string, std::string> snapshot() const;
  OperationStatus write_snapshot();
  OperationStatus load_snapshot();

 private:
  std::filesystem::path snapshot_path_;
  WriteAheadLog wal_;

  mutable std::shared_mutex mutex_;
  std::unordered_map<std::string, std::string> data_;
};

}  // namespace distributedkv

