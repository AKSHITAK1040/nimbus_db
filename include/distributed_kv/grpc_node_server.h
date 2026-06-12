#pragma once

#include "distributed_kv/types.h"
#include "distributed_kv/storage_engine.h"

#include <memory>
#include <grpcpp/grpcpp.h>
#include "distributed_kv.grpc.pb.h"

namespace distributedkv {

class GrpcNodeServer final : public distributedkv::NodeService::Service {
 public:
  GrpcNodeServer(std::shared_ptr<StorageEngine> storage, NodeInfo self);

  grpc::Status Put(grpc::ServerContext* context,
                   const distributedkv::PutRequest* request,
                   distributedkv::PutReply* reply) override;
  grpc::Status Get(grpc::ServerContext* context,
                   const distributedkv::GetRequest* request,
                   distributedkv::GetReply* reply) override;
  grpc::Status Delete(grpc::ServerContext* context,
                      const distributedkv::DeleteRequest* request,
                      distributedkv::DeleteReply* reply) override;
  grpc::Status Ping(grpc::ServerContext* context,
                    const distributedkv::HeartbeatRequest* request,
                    distributedkv::HeartbeatReply* reply) override;
  grpc::Status DumpAll(grpc::ServerContext* context,
                       const distributedkv::DumpRequest* request,
                       distributedkv::DumpReply* reply) override;

 private:
  std::shared_ptr<StorageEngine> storage_;
  NodeInfo self_;
};

}  // namespace distributedkv
