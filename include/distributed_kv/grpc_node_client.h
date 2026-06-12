#pragma once

#include "distributed_kv/node_client.h"

#include <grpcpp/grpcpp.h>
#include "distributed_kv.grpc.pb.h"

namespace distributedkv {

class GrpcNodeClient final : public NodeClient {
 public:
  explicit GrpcNodeClient(std::shared_ptr<grpc::Channel> channel);
  explicit GrpcNodeClient(const std::string& target);

  OperationStatus put(const std::string& key,
                      const std::string& value) override;
  GetResult get(const std::string& key) override;
  OperationStatus erase(const std::string& key) override;
  OperationStatus ping() override;
  std::unordered_map<std::string, std::string> dump_all() override;

 private:
  std::unique_ptr<distributedkv::NodeService::Stub> stub_;
};

}  // namespace distributedkv
