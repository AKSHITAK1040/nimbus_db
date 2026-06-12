#include "distributed_kv/cluster_manager.h"
#include "distributed_kv/grpc_node_client.h"

#include <filesystem>
#include <iostream>
#include <memory>
#include <sstream>
#include <vector>

namespace {

using distributedkv::ClusterManager;
using distributedkv::GrpcNodeClient;
using distributedkv::NodeEndpoint;
using distributedkv::NodeInfo;

struct Args {
  std::vector<std::string> nodes;
  std::string command;
  std::string key;
  std::string value;
};

Args parse(int argc, char** argv) {
  Args args;
  for (int i = 1; i < argc; ++i) {
    std::string arg = argv[i];
    if (arg == "--nodes" && i + 1 < argc) {
      std::stringstream ss(argv[++i]);
      std::string item;
      while (std::getline(ss, item, ',')) {
        args.nodes.push_back(item);
      }
    } else if (arg == "--put" && i + 2 < argc) {
      args.command = "put";
      args.key = argv[++i];
      args.value = argv[++i];
    } else if (arg == "--get" && i + 1 < argc) {
      args.command = "get";
      args.key = argv[++i];
    } else if (arg == "--delete" && i + 1 < argc) {
      args.command = "delete";
      args.key = argv[++i];
    }
  }
  return args;
}

NodeInfo parse_node(const std::string& value) {
  NodeInfo info;
  const auto at = value.find('@');
  const auto colon = value.rfind(':');
  if (at != std::string::npos) {
    info.endpoint.id = value.substr(0, at);
    const auto address = value.substr(at + 1);
    const auto c = address.rfind(':');
    if (c != std::string::npos) {
      info.endpoint.host = address.substr(0, c);
      info.endpoint.port = static_cast<std::uint16_t>(std::stoi(address.substr(c + 1)));
    }
  } else if (colon != std::string::npos) {
    info.endpoint.id = value.substr(0, colon);
    info.endpoint.host = "127.0.0.1";
    info.endpoint.port = static_cast<std::uint16_t>(std::stoi(value.substr(colon + 1)));
  } else {
    info.endpoint.id = value;
  }
  return info;
}

}  // namespace

int main(int argc, char** argv) {
  const auto args = parse(argc, argv);
  if (args.nodes.empty()) {
    std::cerr << "usage: --nodes id@host:port[,id@host:port...] [--put k v|--get k|--delete k]\n";
    return 1;
  }

  ClusterManager cluster;
  for (const auto& node_text : args.nodes) {
    auto info = parse_node(node_text);
    std::string target = info.endpoint.address();
    cluster.register_node(info, std::make_shared<GrpcNodeClient>(target));
  }

  if (args.command == "put") {
    auto status = cluster.put(args.key, args.value);
    std::cout << (status.ok() ? "ok" : "error") << ": " << status.message << '\n';
    return status.ok() ? 0 : 1;
  }
  if (args.command == "get") {
    auto result = cluster.get(args.key);
    if (result.status.ok() && result.value.has_value()) {
      std::cout << *result.value << '\n';
      return 0;
    }
    std::cerr << "error: " << result.status.message << '\n';
    return 1;
  }
  if (args.command == "delete") {
    auto status = cluster.erase(args.key);
    std::cout << (status.ok() ? "ok" : "error") << ": " << status.message << '\n';
    return status.ok() ? 0 : 1;
  }

  for (const auto& node : cluster.nodes()) {
    std::cout << node.endpoint.id << " -> " << node.endpoint.address() << '\n';
  }
  return 0;
}
