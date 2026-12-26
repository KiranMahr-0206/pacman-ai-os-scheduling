import os
import subprocess
from settings import BACKEND_BINARY, BASE_DIR


class BackendConnection:
    # managing subprocess pipe communication with the c backend using plain-text protocol
    def __init__(self, binary_path=BACKEND_BINARY):
        self.binary_path = binary_path
        self.process = None

    def ensure_built(self):
        # compiling c backend automatically with make if binary is missing on ubuntu
        if not os.path.exists(self.binary_path):
            subprocess.run(["make", "-C", BASE_DIR], check=True)
        if not os.path.exists(self.binary_path):
            raise FileNotFoundError(f"c backend binary not found at {self.binary_path}")

    def start(self, scheduler="FCFS", num_ghosts=3, budget_us=3500):
        # launching the compiled c backend process with bidirectional posix pipes
        self.ensure_built()

        self.process = subprocess.Popen(
            [self.binary_path],
            cwd=BASE_DIR,
            stdin=subprocess.PIPE,
            stdout=subprocess.PIPE,
            stderr=subprocess.PIPE,
            text=True,
            bufsize=1,
        )
        return self.send_command(f"INIT {scheduler} {num_ghosts} {budget_us}")

    def parse_response(self, line):
        # parsing pipe-delimited plain-text backend response into a structured dict
        parts = line.strip().split("|")
        if not parts or not parts[0]:
            return {"type": "ERROR", "message": "empty response"}

        msg_type = parts[0]
        fields = {}
        for item in parts[1:]:
            if "=" in item:
                k, v = item.split("=", 1)
                fields[k] = v

        if msg_type != "FRAME_RESULT":
            fields["type"] = msg_type
            return fields

        ai_vals = [
            float(x) if i >= 3 else int(x)
            for i, x in enumerate(fields.get("ai", "4,0,0,0,0.25,0.25,0.25,0.25,0").split(","))
        ]
        metric_vals = [float(x) for x in fields.get("metrics", "0,0,0,0,0,0").split(",")]

        ghosts = []
        raw_ghosts = fields.get("ghosts", "")
        if raw_ghosts:
            for g in raw_ghosts.split(";"):
                vals = g.split(":")
                if len(vals) >= 7:
                    ghosts.append({
                        "id": int(vals[0]),
                        "x": int(vals[1]),
                        "y": int(vals[2]),
                        "dir": int(vals[3]),
                        "temp": vals[4] == "1",
                        "ttl": float(vals[5]),
                        "speed": int(vals[6]),
                    })

        return {
            "type": "FRAME_RESULT",
            "frame": int(fields.get("frame", 0)),
            "scheduler": fields.get("scheduler", "FCFS"),
            "score": int(fields.get("score", 0)),
            "num_ghosts": int(fields.get("num_ghosts", 0)),
            "budget_us": int(fields.get("budget_us", 3500)),
            "cpu_used_us": int(fields.get("cpu_used_us", 0)),
            "ai": {
                "predicted_dir": ai_vals[0],
                "predicted_x": ai_vals[1],
                "predicted_y": ai_vals[2],
                "inference_us": ai_vals[3],
                "probs": ai_vals[4:8],
                "accuracy_pct": ai_vals[8],
            },
            "metrics": {
                "avg_wait_us": metric_vals[0],
                "avg_response_us": metric_vals[1],
                "avg_completion_us": metric_vals[2],
                "important_success_pct": metric_vals[3],
                "miss_rate_pct": metric_vals[4],
                "cpu_util_pct": metric_vals[5],
            },
            "ghosts": ghosts,
        }

    def send_command(self, command):
        # writing a newline-delimited command and parsing the plain-text response
        if not self.process or self.process.poll() is not None:
            return {"type": "ERROR", "message": "backend process is not running"}

        try:
            self.process.stdin.write(command.strip() + "\n")
            self.process.stdin.flush()
            line = self.process.stdout.readline()
            if not line:
                return {"type": "ERROR", "message": "backend closed pipe unexpectedly"}
            return self.parse_response(line)
        except Exception as exc:
            return {"type": "ERROR", "message": str(exc)}

    def send_state(self, frame, pac_x, pac_y, pac_dir, prev_dir, score, dt_ms=100.0):
        # sending current game state frame to c scheduler and worker threads
        cmd = f"STATE {frame} {pac_x} {pac_y} {pac_dir} {prev_dir} {score} {dt_ms:.2f}"
        return self.send_command(cmd)

    def set_scheduler(self, scheduler_name):
        # switching active scheduling policy in backend
        return self.send_command(f"SET_SCHEDULER {scheduler_name}")

    def send_powerup(self, powerup_type):
        # notifying backend of bonus or red ball collection
        return self.send_command(f"POWERUP {powerup_type}")

    def close(self):
        # requesting clean thread shutdown and closing pipes
        if self.process and self.process.poll() is None:
            try:
                self.send_command("QUIT")
                self.process.wait(timeout=2.0)
            except Exception:
                self.process.kill()
        self.process = None
