# System Architecture

## Process Separation & IPC
- **Python Pygame Frontend (`frontend/`)**: Renders the 25x25 maze, pellets, Pac-Man animation, power-up collectibles, and scheduling dashboard. It delegates all ghost AI decisions and OS job scheduling to the C backend over POSIX pipes (`stdin`/`stdout` newline-delimited plain-text protocol).
- **C Backend (`backend/`)**: Runs a POSIX-threaded worker pool (`threads/thread_manager.c`, `threads/synchronization.c`) synchronized with `pthread_mutex_t` and `sem_t` semaphores.

## Pipe Message Format
- Requests from Python to C: `INIT`, `STATE`, `SET_SCHEDULER`, `SET_BUDGET`, `POWERUP`, `RECORD_START`, `RECORD_STOP`, `REPLAY`, `BENCHMARK`, `PING`, `QUIT`.
- Responses from C to Python: Pipe-delimited (`|`) key-value lines such as `FRAME_RESULT|frame=...|scheduler=...|ghosts=...|metrics=...` or `ERROR|message=...`.

## Scheduling Pipeline
1. Frontend transmits `STATE <frame> <pac_x> <pac_y> <pac_dir> <prev_dir> <score> <dt_ms>`.
2. `scheduler_prepare_jobs()` builds a `GhostJob` for each active ghost and identifies the critical nearest ghost.
3. Selected scheduler (`FCFS`, `ROUND_ROBIN`, `PRIORITY`, `HEURISTIC`, `ORACLE`, `AI`) orders or slices jobs within `frame_budget_us`.
4. `thread_manager_dispatch_frame()` wakes each worker thread in scheduled order to execute BFS pathfinding (`ghosts/pathfinding.c`).
5. `metrics.c` accumulates waiting, response, completion, deadline success/miss, CPU utilization, and AI accuracy.
