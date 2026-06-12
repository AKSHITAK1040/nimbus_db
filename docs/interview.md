# Interview Answer

## 30-Second Version

I built a distributed key-value store in C++17 using gRPC to practice core distributed systems concepts like consistent hashing, quorum replication, fault tolerance, and persistence. The system routes requests through a coordinator, replicates data across three nodes, persists writes with a WAL, and uses heartbeats plus recovery logic to handle node failures.

## 2-Minute Version

The project is a multi-node distributed key-value store designed around a coordinator-node split. The coordinator owns membership, consistent hashing, replica selection, and quorum routing. Storage nodes expose a gRPC service and keep their local state in a thread-safe in-memory map backed by a write-ahead log for durability.

For placement, I used consistent hashing with virtual nodes so keys are spread evenly and the system can scale without reassigning every key. For reliability, I used a replication factor of 3 with quorum reads and writes so the cluster can keep serving requests even if a node is unavailable.

I also added heartbeat-based failure detection and a recovery flow so a node can be marked unhealthy, removed from serving traffic, and later repaired by pulling data back from healthy peers. The implementation is structured to be easy to test, with separate layers for storage, hashing, replication, and recovery.

## What I Would Emphasize in an Interview

- I focused on system design, not just CRUD code.
- I used quorum semantics to balance availability and consistency.
- I separated persistence, hashing, replication, and recovery into clean modules.
- I added tests and benchmark tooling so the system is measurable, not just functional.
- The hardest part was reasoning about failure cases and making sure the system stayed correct under partial outages.

## Likely Follow-Up Questions

- Why consistent hashing instead of modulo-based partitioning?
- Why choose replication factor 3 and quorum 2/2?
- How does the WAL help during restarts?
- What happens when a node misses heartbeats?
- How would you add leader election or anti-entropy repair?

