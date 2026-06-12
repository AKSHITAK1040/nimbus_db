#include "distributed_kv/grpc_node_server.h"

#include <chrono>

namespace distributedkv {

GrpcNodeServer::GrpcNodeServer(std::shared_ptr<StorageEngine> storage, NodeInfo self)
    : storage_(std::move(storage)), self_(std::move(self)) {}

grpc::Status GrpcNodeServer::Put(grpc::ServerContext*,
                                 const distributedkv::PutRequest* request,
                                 distributedkv::PutReply* reply) {
  auto status = storage_->put(request->key(), request->value());
  reply->set_ok(status.ok());
  reply->set_message(status.message);
  return grpc::Status::OK;
}

grpc::Status GrpcNodeServer::Get(grpc::ServerContext*,
                                 const distributedkv::GetRequest* request,
                                 distributedkv::GetReply* reply) {
  auto value = storage_->get(request->key());
  if (!value.has_value()) {
    reply->set_found(false);
    reply->set_message("not found");
    return grpc::Status::OK;
  }

  reply->set_found(true);
  reply->set_value(*value);
  reply->set_message("ok");
  return grpc::Status::OK;
}

grpc::Status GrpcNodeServer::Delete(grpc::ServerContext*,
                                    const distributedkv::DeleteRequest* request,
                                    distributedkv::DeleteReply* reply) {
  auto status = storage_->erase(request->key());
  reply->set_ok(status.ok());
  reply->set_message(status.message);
  return grpc::Status::OK;
}

grpc::Status GrpcNodeServer::Ping(grpc::ServerContext*,
                                  const distributedkv::HeartbeatRequest*,
                                  distributedkv::HeartbeatReply* reply) {
  self_.healthy = true;
  self_.last_heartbeat = std::chrono::system_clock::now();
  reply->set_ok(true);
  reply->set_node_id(self_.endpoint.id);
  const auto now = std::chrono::duration_cast<std::chrono::milliseconds>(
      std::chrono::system_clock::now().time_since_epoch());
  reply->set_unix_time_ms(now.count());
  return grpc::Status::OK;
}

grpc::Status GrpcNodeServer::DumpAll(grpc::ServerContext*,
                                     const distributedkv::DumpRequest*,
                                     distributedkv::DumpReply* reply) {
  const auto data = storage_->snapshot();
  for (const auto& [key, value] : data) {
    auto* entry = reply->add_entries();
    entry->set_key(key);
    entry->set_value(value);
  }
  return grpc::Status::OK;
}

}  // namespace distributedkv
