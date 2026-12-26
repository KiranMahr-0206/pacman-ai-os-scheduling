import csv
import os


def prepare_features(input_csv="data/game_logs/training_raw.csv", output_csv="data/training/features.csv"):
    # transforming raw trajectory rows into normalized 8-feature logistic regression vectors
    base_dir = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
    if not os.path.isabs(input_csv):
        input_csv = os.path.join(base_dir, input_csv)
    if not os.path.isabs(output_csv):
        output_csv = os.path.join(base_dir, output_csv)
    if not os.path.exists(input_csv):
        raise FileNotFoundError(f"missing raw gameplay log: {input_csv}")

    os.makedirs(os.path.dirname(output_csv), exist_ok=True)
    prepared = []

    with open(input_csv, "r") as fp:
        reader = csv.DictReader(fp)
        for row in reader:
            px = float(row["pac_x"]) / 24.0
            py = float(row["pac_y"]) / 24.0
            prev_dir = int(row["prev_dir"])

            prev_dx = 1.0 if prev_dir == 1 else (-1.0 if prev_dir == 3 else 0.0)
            prev_dy = 1.0 if prev_dir == 2 else (-1.0 if prev_dir == 0 else 0.0)

            prepared.append([
                f"{px:.6f}",
                f"{py:.6f}",
                f"{prev_dx:.1f}",
                f"{prev_dy:.1f}",
                row["open_up"],
                row["open_right"],
                row["open_down"],
                row["open_left"],
                row["target_dir"],
            ])

    with open(output_csv, "w", newline="") as fp:
        writer = csv.writer(fp)
        writer.writerow([
            "pac_x_norm", "pac_y_norm", "prev_dx", "prev_dy",
            "open_up", "open_right", "open_down", "open_left", "label",
        ])
        writer.writerows(prepared)

    print(f"prepared {len(prepared)} feature rows into {output_csv}")


if __name__ == "__main__":
    prepare_features()
