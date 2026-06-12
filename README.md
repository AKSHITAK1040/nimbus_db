# DistributedKV

A distributed key-value storage system in C++17 with gRPC, consistent hashing, quorum-based replication, WAL-backed persistence, heartbeat-driven failure detection, and automatic recovery.

## Project Story

DistributedKV was built to mirror the core ideas behind real-world fault-tolerant storage systems. The goal was to design a multi-node architecture that could continue serving data even when individual nodes failed, while keeping the implementation clean enough to discuss in an internship interview.

At a high level, the coordinator uses consistent hashing to choose replica nodes for each key, then routes reads and writes with quorum semantics so the cluster can tolerate partial failure. Each node owns a local storage engine backed by a write-ahead log, which makes writes durable before they are exposed in memory. Heartbeats keep node health visible to the cluster, and the recovery flow restores data to nodes after restart or outage.

This project is intentionally focused on system design and implementation quality: clear module boundaries, thread-safe storage, persistent state, and a testable architecture that can be explained end to end.

## What It Demonstrates

- Multi-node distributed systems design
- gRPC service communication
- Consistent hashing with virtual nodes
- Replication factor of 3
- Quorum reads and writes
- WAL-backed persistence and snapshot support
- Thread-safe access with `std::shared_mutex`
- Heartbeat-based node health checks
- Recovery and data rebalancing
- Unit tests and benchmark tooling

## Build

Requires:

- CMake 3.20+
- A C++17 compiler
- Protobuf
- gRPC

Example:

```bash
cmake -S . -B build
cmake --build build --config Release
ctest --test-dir build
```

## Run a node

```bash
build/distributedkv_node --id node-a --host 127.0.0.1 --port 50051 --wal data/node-a.wal
```

## Run the coordinator

```bash
build/distributedkv_coordinator --nodes node-a@127.0.0.1:50051,node-b@127.0.0.1:50052
```

Supported operations:

- `--put key value`
- `--get key`
- `--delete key`

## Tests

```bash
build/distributedkv_tests
```

## Benchmark

```bash
build/distributedkv_benchmark
```

## Resume Bullet

Built a distributed key-value storage system in C++ with gRPC, consistent hashing, quorum-based replication, heartbeat-driven failure detection, automatic recovery, and WAL-backed persistence to enable fault-tolerant multi-node storage.
