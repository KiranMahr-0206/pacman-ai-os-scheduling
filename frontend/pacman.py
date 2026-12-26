import math
import pygame
from settings import CELL_SIZE, COLOR_PACMAN, MAZE_COLS

DIR_DELTAS = {
    0: (0, -1),
    1: (1, 0),
    2: (0, 1),
    3: (-1, 0),
    4: (0, 0),
}


class PacMan:
    # handling pacman position, input direction, and mouth animation
    def __init__(self, x=12, y=16):
        self.x = x
        self.y = y
        self.dir = 1
        self.prev_dir = 1
        self.desired_dir = 1
        self.frame_phase = 0

    def set_desired_direction(self, direction):
        # queuing player movement direction
        self.desired_dir = direction

    def update(self, maze):
        # calculating pacman's next position along walkable tiles
        self.prev_dir = self.dir
        dx, dy = DIR_DELTAS[self.desired_dir]
        nx = (self.x + dx) % MAZE_COLS if self.y == 10 else self.x + dx
        ny = self.y + dy
        if maze.is_walkable(nx, ny):
            self.dir = self.desired_dir
            self.x = nx
            self.y = ny
        else:
            dx, dy = DIR_DELTAS[self.dir]
            nx = (self.x + dx) % MAZE_COLS if self.y == 10 else self.x + dx
            ny = self.y + dy
            if maze.is_walkable(nx, ny):
                self.x = nx
                self.y = ny
        self.frame_phase = (self.frame_phase + 1) % 6

    def draw(self, surface, offset_y=56):
        # rendering animated pacman circle with directional mouth wedge
        cx = self.x * CELL_SIZE + CELL_SIZE // 2
        cy = offset_y + self.y * CELL_SIZE + CELL_SIZE // 2
        radius = CELL_SIZE // 2 - 2
        pygame.draw.circle(surface, COLOR_PACMAN, (cx, cy), radius)

        if self.frame_phase < 4:
            angles = {1: 0, 2: 90, 3: 180, 0: 270, 4: 0}
            base = math.radians(angles.get(self.dir, 0))
            spread = math.radians(28)
            p1 = (cx, cy)
            p2 = (cx + radius * math.cos(base - spread), cy + radius * math.sin(base - spread))
            p3 = (cx + radius * math.cos(base + spread), cy + radius * math.sin(base + spread))
            pygame.draw.polygon(surface, (15, 23, 42), [p1, p2, p3])
