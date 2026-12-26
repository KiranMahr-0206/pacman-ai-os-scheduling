import pygame
from settings import BOARD_WIDTH, COLOR_PANEL, COLOR_TEXT, COLOR_MUTED


class Dashboard:
    # displaying live scheduler metrics, cpu budget usage, and ai predictions
    def __init__(self):
        self.latest_frame = {}

    def update(self, frame_payload):
        # storing latest scheduling telemetry returned by c backend
        if frame_payload and frame_payload.get("type") == "FRAME_RESULT":
            self.latest_frame = frame_payload

    def draw(self, surface, font, offset_y=56):
        # rendering scheduler metrics side panel
        x0 = BOARD_WIDTH + 12
        pygame.draw.rect(surface, COLOR_PANEL, (BOARD_WIDTH + 4, offset_y, 330, 646), border_radius=8)

        metrics = self.latest_frame.get("metrics", {})
        ai = self.latest_frame.get("ai", {})
        dir_names = {0: "UP", 1: "RIGHT", 2: "DOWN", 3: "LEFT", 4: "NONE"}

        lines = [
            f"Scheduler: {self.latest_frame.get('scheduler', 'FCFS')}",
            f"Active Ghosts: {self.latest_frame.get('num_ghosts', 3)}",
            f"CPU Used: {self.latest_frame.get('cpu_used_us', 0)} / {self.latest_frame.get('budget_us', 3500)} us",
            f"Avg Wait: {metrics.get('avg_wait_us', 0.0):.1f} us",
            f"Avg Response: {metrics.get('avg_response_us', 0.0):.1f} us",
            f"Avg Completion: {metrics.get('avg_completion_us', 0.0):.1f} us",
            f"Deadline Success: {metrics.get('important_success_pct', 0.0):.1f}%",
            f"Miss Rate: {metrics.get('miss_rate_pct', 0.0):.1f}%",
            f"CPU Utilization: {metrics.get('cpu_util_pct', 0.0):.1f}%",
            "--- AI Logistic Regression ---",
            f"Predicted Move: {dir_names.get(ai.get('predicted_dir', 4), 'NONE')}",
            f"AI Accuracy: {ai.get('accuracy_pct', 0.0):.1f}%",
            f"Inference Time: {ai.get('inference_us', 0.0):.2f} us",
        ]

        y = offset_y + 18
        for idx, line in enumerate(lines):
            color = COLOR_MUTED if line.startswith("---") else COLOR_TEXT
            rendered = font.render(line, True, color)
            surface.blit(rendered, (x0 + 8, y + idx * 28))
