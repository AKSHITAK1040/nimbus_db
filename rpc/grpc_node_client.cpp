#include "distributed_kv/grpc_node_client.h"

#include "distributed_kv/grpc_node_server.h"

namespace distributedkv {

namespace {
OperationStatus from_grpc(const grpc::Status& status, bool application_ok = true,
                          std::string message_prefix = {}) {
  if (!status.ok()) {
    const auto message = message_prefix.empty()
                             ? status.error_message()
                             : message_prefix + ": " + status.error_message();
    return OperationStatus::Unavailable(message);
  }
  if (!application_ok) {
    return OperationStatus::Unavailable(message_prefix.empty() ? "application error"
                                                               : message_prefix);
  }
  return OperationStatus::Ok();
}
}  // namespace

GrpcNodeClient::GrpcNodeClient(std::shared_ptr<grpc::Channel> channel)
    : stub_(distributedkv::NodeService::NewStub(std::move(channel))) {}

GrpcNodeClient::GrpcNodeClient(const std::string& target)
    : GrpcNodeClient(grpc::CreateChannel(target, grpc::InsecureChannelCredentials())) {}

OperationStatus GrpcNodeClient::put(const std::string& key, const std::string& value) {
  distributedkv::PutRequest request;
  request.set_key(key);
  request.set_value(value);

  distributedkv::PutReply reply;
  grpc::ClientContext context;
  auto status = stub_->Put(&context, request, &reply);
  if (!status.ok() || !reply.ok()) {
    return from_grpc(status, reply.ok(), reply.message());
  }
  return OperationStatus::Ok(reply.message());
}

GetResult GrpcNodeClient::get(const std::string& key) {
  distributedkv::GetRequest request;
  request.set_key(key);
  distributedkv::GetReply reply;
  grpc::ClientContext context;
  auto status = stub_->Get(&context, request, &reply);
  if (!status.ok()) {
    return {from_grpc(status), std::nullopt};
  }
  if (!reply.found()) {
    return {OperationStatus::NotFound(reply.message()), std::nullopt};
  }
  return {OperationStatus::Ok(), reply.value()};
}

OperationStatus GrpcNodeClient::erase(const std::string& key) {
  distributedkv::DeleteRequest request;
  request.set_key(key);
  distributedkv::DeleteReply reply;
  grpc::ClientContext context;
  auto status = stub_->Delete(&context, request, &reply);
  if (!status.ok() || !reply.ok()) {
    return from_grpc(status, reply.ok(), reply.message());
  }
  return OperationStatus::Ok(reply.message());
}

OperationStatus GrpcNodeClient::ping() {
  distributedkv::HeartbeatRequest request;
  distributedkv::HeartbeatReply reply;
  grpc::ClientContext context;
  auto status = stub_->Ping(&context, request, &reply);
  if (!status.ok() || !reply.ok()) {
    return from_grpc(status, reply.ok(), "heartbeat failed");
  }
  return OperationStatus::Ok();
}

std::unordered_map<std::string, std::string> GrpcNodeClient::dump_all() {
  distributedkv::DumpRequest request;
  distributedkv::DumpReply reply;
  grpc::ClientContext context;
  auto status = stub_->DumpAll(&context, request, &reply);
  if (!status.ok()) {
    return {};
  }

  std::unordered_map<std::string, std::string> snapshot;
  for (const auto& entry : reply.entries()) {
    snapshot[entry.key()] = entry.value();
  }
  return snapshot;
}

}  // namespace distributedkv
