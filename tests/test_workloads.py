import csv
import io
import os
import subprocess
import unittest


class TestWorkloadReliability(unittest.TestCase):
    # verifying normal, heavy, and boundary workloads through compiled c backend
    BACKEND = os.path.join(os.path.dirname(__file__), "..", "build", "pacman_backend")

    def run_mode(self, mode, frames=60):
        proc = subprocess.run(
            [self.BACKEND, "--benchmark", mode, str(frames)],
            capture_output=True,
            text=True,
            check=True,
        )
        reader = csv.DictReader(io.StringIO(proc.stdout))
        return list(reader)

    def test_normal_workload(self):
        rows = self.run_mode("NORMAL", 60)
        self.assertEqual(len(rows), 6)

    def test_heavy_workload(self):
        rows = self.run_mode("HEAVY", 60)
        self.assertEqual(len(rows), 6)
        heuristic = next(r for r in rows if r["scheduler"] == "HEURISTIC")
        fcfs = next(r for r in rows if r["scheduler"] == "FCFS")
        self.assertGreaterEqual(
            float(heuristic["important_success_pct"]),
            float(fcfs["important_success_pct"]),
        )

    def test_boundary_invalid_input(self):
        proc = subprocess.Popen(
            [self.BACKEND],
            stdin=subprocess.PIPE,
            stdout=subprocess.PIPE,
            text=True,
        )
        out, _ = proc.communicate("SET_SCHEDULER BAD_ALGO\nQUIT\n", timeout=5)
        self.assertIn("ERROR|", out)


if __name__ == "__main__":
    unittest.main()
