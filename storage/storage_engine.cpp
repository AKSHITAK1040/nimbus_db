#include "distributed_kv/storage_engine.h"

#include <filesystem>
#include <fstream>
#include <mutex>

namespace distributedkv {

StorageEngine::StorageEngine(std::filesystem::path wal_path,
                             std::filesystem::path snapshot_path)
    : snapshot_path_(std::move(snapshot_path)), wal_(std::move(wal_path)) {}

OperationStatus StorageEngine::load() {
  auto snapshot_status = load_snapshot();
  if (!snapshot_status.ok() && snapshot_status.code != StatusCode::kNotFound) {
    return snapshot_status;
  }

  std::unique_lock lock(mutex_);
  auto replay_status = wal_.replay([this](bool is_delete, const std::string& key,
                                          const std::string& value) {
    if (is_delete) {
      data_.erase(key);
    } else {
      data_[key] = value;
    }
  });
  return replay_status;
}

OperationStatus StorageEngine::put(const std::string& key, const std::string& value) {
  std::unique_lock lock(mutex_);
  auto wal_status = wal_.append_put(key, value);
  if (!wal_status.ok()) {
    return wal_status;
  }
  data_[key] = value;
  return OperationStatus::Ok();
}

OperationStatus StorageEngine::erase(const std::string& key) {
  std::unique_lock lock(mutex_);
  auto wal_status = wal_.append_delete(key);
  if (!wal_status.ok()) {
    return wal_status;
  }
  data_.erase(key);
  return OperationStatus::Ok();
}

std::optional<std::string> StorageEngine::get(const std::string& key) const {
  std::shared_lock lock(mutex_);
  auto it = data_.find(key);
  if (it == data_.end()) {
    return std::nullopt;
  }
  return it->second;
}

std::unordered_map<std::string, std::string> StorageEngine::snapshot() const {
  std::shared_lock lock(mutex_);
  return data_;
}

OperationStatus StorageEngine::write_snapshot() {
  if (snapshot_path_.empty()) {
    return OperationStatus::FailedPrecondition("snapshot path is not configured");
  }

  const auto parent = snapshot_path_.parent_path();
  if (!parent.empty()) {
    std::filesystem::create_directories(parent);
  }

  std::ofstream out(snapshot_path_, std::ios::binary | std::ios::trunc);
  if (!out.is_open()) {
    return OperationStatus::Internal("unable to write snapshot");
  }

  auto data = snapshot();
  const std::uint32_t count = static_cast<std::uint32_t>(data.size());
  out.write(reinterpret_cast<const char*>(&count), sizeof(count));
  for (const auto& [key, value] : data) {
    const std::uint32_t key_len = static_cast<std::uint32_t>(key.size());
    const std::uint32_t value_len = static_cast<std::uint32_t>(value.size());
    out.write(reinterpret_cast<const char*>(&key_len), sizeof(key_len));
    out.write(reinterpret_cast<const char*>(&value_len), sizeof(value_len));
    out.write(key.data(), static_cast<std::streamsize>(key.size()));
    out.write(value.data(), static_cast<std::streamsize>(value.size()));
  }

  if (!out.good()) {
    return OperationStatus::Internal("failed while writing snapshot");
  }
  return OperationStatus::Ok();
}

OperationStatus StorageEngine::load_snapshot() {
  if (snapshot_path_.empty() || !std::filesystem::exists(snapshot_path_)) {
    return OperationStatus::NotFound("snapshot not found");
  }

  std::ifstream in(snapshot_path_, std::ios::binary);
  if (!in.is_open()) {
    return OperationStatus::Internal("unable to read snapshot");
  }

  std::uint32_t count = 0;
  if (!in.read(reinterpret_cast<char*>(&count), sizeof(count))) {
    return OperationStatus::Internal("snapshot header is corrupt");
  }

  std::unordered_map<std::string, std::string> loaded;
  for (std::uint32_t i = 0; i < count; ++i) {
    std::uint32_t key_len = 0;
    std::uint32_t value_len = 0;
    if (!in.read(reinterpret_cast<char*>(&key_len), sizeof(key_len)) ||
        !in.read(reinterpret_cast<char*>(&value_len), sizeof(value_len))) {
      return OperationStatus::Internal("snapshot is truncated");
    }

    std::string key(key_len, '\0');
    std::string value(value_len, '\0');
    if (!in.read(key.data(), static_cast<std::streamsize>(key_len)) ||
        !in.read(value.data(), static_cast<std::streamsize>(value_len))) {
      return OperationStatus::Internal("snapshot is truncated");
    }
    loaded.emplace(std::move(key), std::move(value));
  }

  {
    std::unique_lock lock(mutex_);
    data_ = std::move(loaded);
  }

  return OperationStatus::Ok();
}

}  // namespace distributedkv
