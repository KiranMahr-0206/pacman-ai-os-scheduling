import csv
import os
import random

# defining default maze dimensions and movement deltas
MAZE_ROWS = 25
MAZE_COLS = 25
DIR_DELTAS = {0: (0, -1), 1: (1, 0), 2: (0, 1), 3: (-1, 0)}


def collect_gameplay_samples(output_csv="data/game_logs/training_raw.csv", num_episodes=25, steps_per_episode=150):
    base_dir = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
    if not os.path.isabs(output_csv):
        output_csv = os.path.join(base_dir, output_csv)

    # importing maze layout from frontend module or falling back to standard corridor bounds
    try:
        import sys
        sys.path.append(os.path.join(base_dir, "frontend"))
        from maze import DEFAULT_MAZE
        grid = DEFAULT_MAZE
    except Exception:
        grid = [[0 if 1 <= r < 24 and 1 <= c < 24 else 1 for c in range(25)] for r in range(25)]

    os.makedirs(os.path.dirname(output_csv), exist_ok=True)
    rows = []

    for ep in range(num_episodes):
        x, y, direction = 12, 16, random.choice([0, 1, 2, 3])
        for step in range(steps_per_episode):
            prev_dir = direction
            open_dirs = []
            for d, (dx, dy) in DIR_DELTAS.items():
                nx, ny = (x + dx) % MAZE_COLS if y == 10 else x + dx, y + dy
                if 0 <= nx < MAZE_COLS and 0 <= ny < MAZE_ROWS and grid[ny][nx] != 1:
                    open_dirs.append(d)

            if not open_dirs:
                break

            # choosing continuation with high probability to mimic real player corridor runs
            if prev_dir in open_dirs and random.random() < 0.78:
                next_dir = prev_dir
            else:
                non_reverse = [d for d in open_dirs if d != (prev_dir + 2) % 4]
                next_dir = random.choice(non_reverse if non_reverse else open_dirs)

            rows.append([
                ep, step, x, y, prev_dir,
                1 if 0 in open_dirs else 0,
                1 if 1 in open_dirs else 0,
                1 if 2 in open_dirs else 0,
                1 if 3 in open_dirs else 0,
                next_dir,
            ])

            dx, dy = DIR_DELTAS[next_dir]
            x = (x + dx) % MAZE_COLS if y == 10 else x + dx
            y = y + dy
            direction = next_dir

    with open(output_csv, "w", newline="") as fp:
        writer = csv.writer(fp)
        writer.writerow([
            "episode", "step", "pac_x", "pac_y", "prev_dir",
            "open_up", "open_right", "open_down", "open_left", "target_dir",
        ])
        writer.writerows(rows)

    print(f"collected {len(rows)} samples into {output_csv}")


if __name__ == "__main__":
    collect_gameplay_samples()
