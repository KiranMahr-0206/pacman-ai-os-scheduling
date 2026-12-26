# Test Cases & Workload Verification

| Case | Condition | Expected Behavior |
|---|---|---|
| Normal Workload | 3 ghosts, 3500 us budget | Low miss rate across schedulers; Heuristic/AI prioritize nearest threat |
| Heavy Workload | 6 ghosts, 2600 us budget | Budget contention causes misses under FCFS/Priority; Heuristic/Oracle/AI preserve critical ghost deadlines |
| Boundary Workload | 1 ghost, 850 us tight budget | Graceful partial-slice accounting and deadline miss tracking |
| Red Ball Summon | Extra high-speed ghost for 10s | Worker thread created safely; bounded by `MAX_GHOSTS`; joined cleanly on expiration |
| Invalid Input | Unknown scheduler or missing maze file | Backend returns plain-text `ERROR|message=...` without crashing |
