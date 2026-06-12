# Demo Flow

1. Start three nodes in separate terminals:
   - `distributedkv_node --id node-a --host 127.0.0.1 --port 50051 --wal data/node-a.wal`
   - `distributedkv_node --id node-b --host 127.0.0.1 --port 50052 --wal data/node-b.wal`
   - `distributedkv_node --id node-c --host 127.0.0.1 --port 50053 --wal data/node-c.wal`
2. Run the coordinator:
   - `distributedkv_coordinator --nodes node-a@127.0.0.1:50051,node-b@127.0.0.1:50052,node-c@127.0.0.1:50053 --put hello world`
3. Fetch the key:
   - `distributedkv_coordinator --nodes node-a@127.0.0.1:50051,node-b@127.0.0.1:50052,node-c@127.0.0.1:50053 --get hello`
4. Kill one node, then rerun `--get` or `--put` to see quorum behavior.

