#pragma once

#include <string>
#include <utility>

namespace distributedkv {

enum class StatusCode {
  kOk = 0,
  kNotFound,
  kAlreadyExists,
  kUnavailable,
  kFailedPrecondition,
  kInternal,
};

struct OperationStatus {
  StatusCode code = StatusCode::kOk;
  std::string message;

  static OperationStatus Ok(std::string message = {}) {
    return {StatusCode::kOk, std::move(message)};
  }

  static OperationStatus NotFound(std::string message) {
    return {StatusCode::kNotFound, std::move(message)};
  }

  static OperationStatus AlreadyExists(std::string message) {
    return {StatusCode::kAlreadyExists, std::move(message)};
  }

  static OperationStatus Unavailable(std::string message) {
    return {StatusCode::kUnavailable, std::move(message)};
  }

  static OperationStatus FailedPrecondition(std::string message) {
    return {StatusCode::kFailedPrecondition, std::move(message)};
  }

  static OperationStatus Internal(std::string message) {
    return {StatusCode::kInternal, std::move(message)};
  }

  [[nodiscard]] bool ok() const { return code == StatusCode::kOk; }
};

}  // namespace distributedkv
