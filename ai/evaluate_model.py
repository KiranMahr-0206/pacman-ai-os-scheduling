import csv
import io
import os
import subprocess
import matplotlib.pyplot as plt


def run_backend_benchmark(mode="NORMAL", frames=120):
    # executing compiled c backend benchmark and parsing csv output
    base_dir = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
    binary = os.path.join(base_dir, "build", "pacman_backend")
    proc = subprocess.run(
        [binary, "--benchmark", mode, str(frames)],
        capture_output=True,
        text=True,
        check=True,
    )
    reader = csv.DictReader(io.StringIO(proc.stdout))
    rows = []
    for row in reader:
        rows.append({
            "mode": row["mode"],
            "frames": int(row["frames"]),
            "scheduler": row["scheduler"],
            "avg_wait_us": float(row["avg_wait_us"]),
            "avg_response_us": float(row["avg_response_us"]),
            "avg_completion_us": float(row["avg_completion_us"]),
            "important_success_pct": float(row["important_success_pct"]),
            "miss_rate_pct": float(row["miss_rate_pct"]),
            "cpu_util_pct": float(row["cpu_util_pct"]),
            "ai_accuracy_pct": float(row["ai_accuracy_pct"]),
            "ai_inference_us": float(row["ai_inference_us"]),
        })
    return rows


def save_benchmark_csv(all_rows, out_path):
    # writing combined experimental metrics across all workloads to csv
    os.makedirs(os.path.dirname(out_path), exist_ok=True)
    fieldnames = [
        "mode", "frames", "scheduler", "avg_wait_us", "avg_response_us",
        "avg_completion_us", "important_success_pct", "miss_rate_pct",
        "cpu_util_pct", "ai_accuracy_pct", "ai_inference_us",
    ]
    with open(out_path, "w", newline="") as fp:
        writer = csv.DictWriter(fp, fieldnames=fieldnames)
        writer.writeheader()
        writer.writerows(all_rows)


def plot_comparison(results_by_mode, out_dir="graphs"):
    # generating comparison bar charts for deadline success and waiting time
    base_dir = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
    if not os.path.isabs(out_dir):
        out_dir = os.path.join(base_dir, out_dir)
    os.makedirs(out_dir, exist_ok=True)

    modes = list(results_by_mode.keys())
    schedulers = [r["scheduler"] for r in results_by_mode[modes[0]]]

    fig, axes = plt.subplots(1, 2, figsize=(12, 5))
    x = range(len(schedulers))
    width = 0.25

    for idx, mode in enumerate(modes):
        rows = results_by_mode[mode]
        success = [r["important_success_pct"] for r in rows]
        waits = [r["avg_wait_us"] for r in rows]
        offsets = [pos + idx * width for pos in x]
        axes[0].bar(offsets, success, width=width, label=mode)
        axes[1].bar(offsets, waits, width=width, label=mode)

    axes[0].set_title("Important Ghost Deadline Success Rate (%)")
    axes[0].set_xticks([pos + width for pos in x])
    axes[0].set_xticklabels(schedulers, rotation=25)
    axes[0].legend()

    axes[1].set_title("Average Job Waiting Time (us)")
    axes[1].set_xticks([pos + width for pos in x])
    axes[1].set_xticklabels(schedulers, rotation=25)
    axes[1].legend()

    plt.tight_layout()
    out_path = os.path.join(out_dir, "scheduler_comparison.png")
    plt.savefig(out_path, dpi=150)
    print(f"saved benchmark chart to {out_path}")


if __name__ == "__main__":
    base_dir = os.path.abspath(os.path.join(os.path.dirname(__file__), ".."))
    by_mode = {mode: run_backend_benchmark(mode, 120) for mode in ["NORMAL", "HEAVY", "BOUNDARY"]}
    combined = [row for rows in by_mode.values() for row in rows]
    save_benchmark_csv(combined, os.path.join(base_dir, "data", "results", "benchmark_summary.csv"))
    plot_comparison(by_mode)
