# Pac-Man OS Scheduling & AI Prediction Lab

Modular Pac-Man application combining a Python Pygame frontend with a POSIX-threaded C backend to evaluate six OS scheduling policies (`FCFS`, `Round Robin`, `Priority`, `Heuristic`, `Oracle`, and `AI Logistic Regression`) under Normal, Heavy, and Boundary workloads.

## Ubuntu 24.04 Setup & Run

1. Install system tools and extract the archive:
```bash
sudo apt update && sudo apt install -y build-essential gcc make python3 python3-pip python3-venv unzip
unzip Pacman.zip
cd Pacman
```

2. Build and test the C backend:
```bash
make clean
make
make test
```

3. Set up the Python virtual environment and install dependencies:
```bash
python3 -m venv venv
source venv/bin/activate
pip install --upgrade pip
pip install -r requirements.txt
```

4. Launch the Pygame Pac-Man frontend (connects to the C backend via POSIX pipes):
```bash
python3 frontend/main.py
```

5. Optional AI retraining & benchmark chart generation:
```bash
python3 ai/collect_data.py
python3 ai/prepare_data.py
python3 ai/train_model.py
make
python3 ai/evaluate_model.py
```
