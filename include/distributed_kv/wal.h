#pragma once

#include "distributed_kv/status.h"

#include <cstdint>
#include <filesystem>
#include <functional>
#include <fstream>
#include <string>

namespace distributedkv {

class WriteAheadLog {
 public:
  explicit WriteAheadLog(std::filesystem::path path);

  OperationStatus append_put(const std::string& key, const std::string& value);
  OperationStatus append_delete(const std::string& key);

  using ReplayHandler = std::function<void(bool is_delete, const std::string& key,
                                           const std::string& value)>;
  OperationStatus replay(const ReplayHandler& handler) const;

  [[nodiscard]] const std::filesystem::path& path() const { return path_; }

 private:
  enum class RecordType : std::uint8_t { kPut = 1, kDelete = 2 };

  OperationStatus append_record(RecordType type, const std::string& key,
                                const std::string& value);

  std::filesystem::path path_;
};

}  // namespace distributedkv
