import os

# resolving project root so binary path works from any working directory
BASE_DIR = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
BACKEND_BINARY = os.path.join(BASE_DIR, "build", "pacman_backend")

# defining window dimensions, maze constants, colors, and scheduler options
CELL_SIZE = 26
MAZE_ROWS = 25
MAZE_COLS = 25
BOARD_WIDTH = MAZE_COLS * CELL_SIZE
BOARD_HEIGHT = MAZE_ROWS * CELL_SIZE
PANEL_WIDTH = 340
WINDOW_WIDTH = BOARD_WIDTH + PANEL_WIDTH
WINDOW_HEIGHT = BOARD_HEIGHT + 56
FPS = 12

COLOR_BG = (15, 23, 42)
COLOR_PANEL = (23, 33, 54)
COLOR_WALL = (37, 99, 235)
COLOR_PELLET = (248, 250, 252)
COLOR_PACMAN = (250, 204, 21)
COLOR_BONUS_BALL = (245, 158, 11)
COLOR_RED_BALL = (239, 68, 68)
COLOR_TEXT = (241, 245, 249)
COLOR_MUTED = (148, 163, 184)

GHOST_COLORS = [
    (239, 68, 68),
    (236, 72, 153),
    (6, 182, 212),
    (249, 115, 22),
    (168, 85, 247),
    (34, 197, 94),
    (244, 63, 94),
    (251, 146, 60),
]

SCHEDULERS = [
    "FCFS",
    "ROUND_ROBIN",
    "PRIORITY",
    "HEURISTIC",
    "ORACLE",
    "AI",
]
