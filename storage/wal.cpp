#include "distributed_kv/wal.h"

#include <cstdint>
#include <filesystem>
#include <vector>

namespace distributedkv {

namespace {
template <typename T>
void write_pod(std::ostream& out, const T& value) {
  out.write(reinterpret_cast<const char*>(&value), sizeof(T));
}

template <typename T>
bool read_pod(std::istream& in, T& value) {
  return static_cast<bool>(in.read(reinterpret_cast<char*>(&value), sizeof(T)));
}
}  // namespace

WriteAheadLog::WriteAheadLog(std::filesystem::path path) : path_(std::move(path)) {
  if (!path_.empty()) {
    const auto parent = path_.parent_path();
    if (!parent.empty()) {
      std::filesystem::create_directories(parent);
    }
    std::ofstream create(path_, std::ios::binary | std::ios::out | std::ios::app);
  }
}

OperationStatus WriteAheadLog::append_put(const std::string& key,
                                         const std::string& value) {
  return append_record(RecordType::kPut, key, value);
}

OperationStatus WriteAheadLog::append_delete(const std::string& key) {
  return append_record(RecordType::kDelete, key, {});
}

OperationStatus WriteAheadLog::append_record(RecordType type, const std::string& key,
                                             const std::string& value) {
  if (path_.empty()) {
    return OperationStatus::Ok();
  }

  std::ofstream out(path_, std::ios::binary | std::ios::app);
  if (!out.is_open()) {
    return OperationStatus::Internal("unable to open WAL for append");
  }

  const std::uint8_t type_byte = static_cast<std::uint8_t>(type);
  const std::uint32_t key_len = static_cast<std::uint32_t>(key.size());
  const std::uint32_t value_len = static_cast<std::uint32_t>(value.size());

  write_pod(out, type_byte);
  write_pod(out, key_len);
  write_pod(out, value_len);
  out.write(key.data(), static_cast<std::streamsize>(key.size()));
  out.write(value.data(), static_cast<std::streamsize>(value.size()));
  out.flush();
  if (!out.good()) {
    return OperationStatus::Internal("failed to append WAL record");
  }

  return OperationStatus::Ok();
}

OperationStatus WriteAheadLog::replay(const ReplayHandler& handler) const {
  if (path_.empty() || !std::filesystem::exists(path_)) {
    return OperationStatus::Ok();
  }

  std::ifstream in(path_, std::ios::binary);
  if (!in.is_open()) {
    return OperationStatus::Internal("unable to open WAL for replay");
  }

  while (in.peek() != std::char_traits<char>::eof()) {
    std::uint8_t type_byte = 0;
    std::uint32_t key_len = 0;
    std::uint32_t value_len = 0;

    if (!read_pod(in, type_byte) || !read_pod(in, key_len) ||
        !read_pod(in, value_len)) {
      break;
    }

    std::string key(key_len, '\0');
    std::string value(value_len, '\0');
    if (!in.read(key.data(), static_cast<std::streamsize>(key_len))) {
      break;
    }
    if (!in.read(value.data(), static_cast<std::streamsize>(value_len))) {
      break;
    }

    handler(type_byte == static_cast<std::uint8_t>(RecordType::kDelete), key,
            value);
  }

  return OperationStatus::Ok();
}

}  // namespace distributedkv
