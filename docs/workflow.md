# Experimental & Gameplay Workflow

1. **Build C Backend**: Run `make clean && make` inside `Pacman/`.
2. **Run Unit & Workload Tests**: Run `make test` to execute C unit tests (`test_scheduler`, `test_threads`, `test_ipc`, `test_ai`) and Python workload tests (`test_workloads.py`).
3. **Train AI Weights (Optional Retrain)**:
   - `python3 ai/collect_data.py`
   - `python3 ai/prepare_data.py`
   - `python3 ai/train_model.py` (updates `ai/model_weights.h`)
   - `make` to recompile C inference with updated weights.
4. **Launch Interactive Game**: Run `python3 frontend/main.py` (with Pygame installed) or use the web-based Pac-Man OS Scheduling Lab running on port 3000.
5. **Run Benchmarks & Generate Charts**: Run `python3 ai/evaluate_model.py` or `./build/pacman_backend --benchmark HEAVY 120`.
