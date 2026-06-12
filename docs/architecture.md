# Architecture

The project is organized around four layers:

1. `coordinator/` manages membership, hashing, quorum routing, and recovery.
2. `node/` exposes a gRPC storage server backed by a thread-safe local engine.
3. `storage/` contains persistence and state management, including WAL and snapshot support.
4. `hashing/`, `replication/`, and `recovery/` implement the distributed data-placement logic.

## Data flow

1. A client request enters the coordinator.
2. The coordinator uses consistent hashing to pick the replica set.
3. The replication manager fans the operation out to nodes and waits for quorum.
4. Each node persists to WAL before mutating in-memory state.
5. Heartbeats and recovery flows keep the cluster repairable after failures.

## Resume-friendly features

- C++17
- gRPC transport
- Consistent hashing with virtual nodes
- Replication factor 3
- Quorum reads and writes
- Persistent WAL-based storage
- Thread-safe storage engine
- Heartbeat and recovery flow
- Unit tests and benchmarks

