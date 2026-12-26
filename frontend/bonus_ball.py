import random
import time
import pygame
from settings import CELL_SIZE, COLOR_BONUS_BALL


class BonusBall:
    # managing the golden bonus ball (+20 points, 5-second visibility)
    def __init__(self):
        self.active = False
        self.x = 0
        self.y = 0
        self.spawn_time = 0.0
        self.duration = 5.0

    def spawn(self, maze):
        # placing golden bonus ball on a random valid maze tile
        cells = maze.valid_spawn_cells()
        if not cells:
            return
        self.x, self.y = random.choice(cells)
        self.spawn_time = time.time()
        self.active = True

    def update(self, pacman):
        # checking expiration and pacman pickup for golden bonus ball
        if not self.active:
            return False
        if time.time() - self.spawn_time >= self.duration:
            self.active = False
            return False
        if pacman.x == self.x and pacman.y == self.y:
            self.active = False
            return True
        return False

    def draw(self, surface, offset_y=56):
        # rendering larger golden bonus sphere with remaining seconds ring
        if not self.active:
            return
        cx = self.x * CELL_SIZE + CELL_SIZE // 2
        cy = offset_y + self.y * CELL_SIZE + CELL_SIZE // 2
        pygame.draw.circle(surface, COLOR_BONUS_BALL, (cx, cy), 8)
        pygame.draw.circle(surface, (254, 243, 199), (cx - 2, cy - 2), 2)
