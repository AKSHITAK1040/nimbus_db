#include "distributed_kv/grpc_node_server.h"

#include <filesystem>
#include <iostream>
#include <memory>
#include <string>

namespace {

struct NodeConfig {
  std::string id = "node-1";
  std::string host = "0.0.0.0";
  std::uint16_t port = 50051;
  std::filesystem::path wal_path = "data/node.wal";
  std::filesystem::path snapshot_path = "data/node.snapshot";
};

NodeConfig parse(int argc, char** argv) {
  NodeConfig config;
  for (int i = 1; i < argc; ++i) {
    std::string arg = argv[i];
    if (arg == "--id" && i + 1 < argc) config.id = argv[++i];
    else if (arg == "--host" && i + 1 < argc) config.host = argv[++i];
    else if (arg == "--port" && i + 1 < argc) config.port = static_cast<std::uint16_t>(std::stoi(argv[++i]));
    else if (arg == "--wal" && i + 1 < argc) config.wal_path = argv[++i];
    else if (arg == "--snapshot" && i + 1 < argc) config.snapshot_path = argv[++i];
  }
  return config;
}

}  // namespace

int main(int argc, char** argv) {
  const auto config = parse(argc, argv);
  distributedkv::NodeInfo self;
  self.endpoint.id = config.id;
  self.endpoint.host = config.host;
  self.endpoint.port = config.port;

  auto storage = std::make_shared<distributedkv::StorageEngine>(config.wal_path,
                                                                config.snapshot_path);
  const auto load_status = storage->load();
  if (!load_status.ok() && load_status.code != distributedkv::StatusCode::kNotFound) {
    std::cerr << "failed to load storage: " << load_status.message << '\n';
    return 1;
  }

  distributedkv::GrpcNodeServer service(std::move(storage), self);
  const std::string server_address = config.host + ":" + std::to_string(config.port);

  grpc::ServerBuilder builder;
  builder.AddListeningPort(server_address, grpc::InsecureServerCredentials());
  builder.RegisterService(&service);

  std::unique_ptr<grpc::Server> server(builder.BuildAndStart());
  if (!server) {
    std::cerr << "failed to start gRPC server on " << server_address << '\n';
    return 1;
  }

  std::cout << "Node " << config.id << " listening on " << server_address << '\n';
  server->Wait();
  return 0;
}
