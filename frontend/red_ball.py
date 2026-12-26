import random
import time
import pygame
from settings import CELL_SIZE, COLOR_RED_BALL


class RedBall:
    # managing the red ghost summoning ball
    def __init__(self):
        self.active = False
        self.x = 0
        self.y = 0
        self.spawn_time = 0.0
        self.duration = 8.0

    def spawn(self, maze):
        # placing red summoning ball on a random valid maze tile
        cells = maze.valid_spawn_cells()
        if not cells:
            return
        self.x, self.y = random.choice(cells)
        self.spawn_time = time.time()
        self.active = True

    def update(self, pacman):
        # checking expiration and pickup for temporary ghost summoning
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
        # rendering red special ball with outer ring
        if not self.active:
            return
        cx = self.x * CELL_SIZE + CELL_SIZE // 2
        cy = offset_y + self.y * CELL_SIZE + CELL_SIZE // 2
        pygame.draw.circle(surface, COLOR_RED_BALL, (cx, cy), 8)
        pygame.draw.circle(surface, (254, 202, 202), (cx, cy), 10, 1)
