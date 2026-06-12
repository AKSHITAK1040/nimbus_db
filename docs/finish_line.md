# Finish Line Checklist

This project is already strong enough for a resume and interview discussion. To call it fully done, we should close the remaining verification and hardening gaps.

## Must Complete

- [ ] Run a full local build on the target machine
- [ ] Run `distributedkv_tests` successfully
- [ ] Run `distributedkv_benchmark` and record results
- [ ] Start 3 real node processes and verify read/write flow end to end
- [ ] Kill one node and confirm quorum behavior still works
- [ ] Restart a node and confirm recovery restores data correctly
- [ ] Verify WAL replay after restart
- [ ] Confirm snapshot save/load works in practice

## Strongly Recommended

- [ ] Add more integration tests that use real gRPC processes
- [ ] Improve error handling for partial replica failures
- [ ] Add structured logging for coordinator and nodes
- [ ] Add metrics for request latency, quorum success, and node health
- [ ] Add a simple demo script for launching the cluster locally

## Nice To Have

- [ ] Add leader election
- [ ] Add anti-entropy repair
- [ ] Add background snapshotting
- [ ] Add a health endpoint or metrics endpoint
- [ ] Add CI for Windows and Linux

## Definition of Done

The project is "100% done" when:

1. It builds cleanly on the target OS.
2. Tests pass.
3. The multi-node demo works end to end.
4. Failure and recovery behavior are verified.
5. The README/demo instructions match the actual behavior.

