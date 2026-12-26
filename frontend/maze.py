import pygame
from settings import CELL_SIZE, COLOR_WALL, COLOR_PELLET, MAZE_ROWS, MAZE_COLS

DEFAULT_MAZE = [
    [1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1],
    [1,2,2,2,2,2,2,2,2,2,2,2,1,2,2,2,2,2,2,2,2,2,2,2,1],
    [1,2,1,1,1,2,1,1,1,1,1,2,1,2,1,1,1,1,1,2,1,1,1,2,1],
    [1,2,1,1,1,2,1,1,1,1,1,2,1,2,1,1,1,1,1,2,1,1,1,2,1],
    [1,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,1],
    [1,2,1,1,1,2,1,2,1,1,1,1,1,1,1,1,1,2,1,2,1,1,1,2,1],
    [1,2,2,2,2,2,1,2,2,2,2,2,1,2,2,2,2,2,1,2,2,2,2,2,1],
    [1,1,1,1,1,2,1,1,1,1,1,0,1,0,1,1,1,1,1,2,1,1,1,1,1],
    [1,1,1,1,1,2,1,0,0,0,0,0,0,0,0,0,0,0,1,2,1,1,1,1,1],
    [1,1,1,1,1,2,1,0,1,1,1,0,0,0,1,1,1,0,1,2,1,1,1,1,1],
    [0,0,0,0,0,2,0,0,1,0,0,0,0,0,0,0,1,0,0,2,0,0,0,0,0],
    [1,1,1,1,1,2,1,0,1,0,0,0,0,0,0,0,1,0,1,2,1,1,1,1,1],
    [1,1,1,1,1,2,1,0,1,1,1,1,1,1,1,1,1,0,1,2,1,1,1,1,1],
    [1,1,1,1,1,2,1,0,0,0,0,0,0,0,0,0,0,0,1,2,1,1,1,1,1],
    [1,2,2,2,2,2,2,2,2,2,2,2,1,2,2,2,2,2,2,2,2,2,2,2,1],
    [1,2,1,1,1,2,1,1,1,1,1,2,1,2,1,1,1,1,1,2,1,1,1,2,1],
    [1,2,2,2,1,2,2,2,2,2,2,2,0,2,2,2,2,2,2,2,1,2,2,2,1],
    [1,1,1,2,1,2,1,2,1,1,1,1,1,1,1,1,1,2,1,2,1,2,1,1,1],
    [1,2,2,2,2,2,1,2,2,2,2,2,1,2,2,2,2,2,1,2,2,2,2,2,1],
    [1,2,1,1,1,1,1,1,1,1,1,2,1,2,1,1,1,1,1,1,1,1,1,2,1],
    [1,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,1],
    [1,2,1,1,1,2,1,1,1,2,1,1,1,1,1,2,1,1,1,2,1,1,1,2,1],
    [1,2,2,2,1,2,2,2,2,2,2,2,1,2,2,2,2,2,2,2,1,2,2,2,1],
    [1,2,2,2,2,2,1,2,2,2,2,2,2,2,2,2,2,2,1,2,2,2,2,2,1],
    [1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1],
]


class Maze:
    # storing and rendering the 25x25 maze grid and pellets
    def __init__(self):
        self.grid = [row[:] for row in DEFAULT_MAZE]

    def is_walkable(self, x, y):
        # checking whether maze cell is open
        if 0 <= x < MAZE_COLS and 0 <= y < MAZE_ROWS:
            return self.grid[y][x] != 1
        return False

    def valid_spawn_cells(self):
        # returning all walkable non-wall cells for power-up spawning
        cells = []
        for r in range(MAZE_ROWS):
            for c in range(MAZE_COLS):
                if self.grid[r][c] != 1:
                    cells.append((c, r))
        return cells

    def remaining_pellets(self):
        # counting remaining pellets on the board
        return sum(1 for row in self.grid for cell in row if cell == 2)

    def draw(self, surface, offset_y=56):
        # drawing maze walls and collectible pellets
        for r in range(MAZE_ROWS):
            for c in range(MAZE_COLS):
                px = c * CELL_SIZE
                py = offset_y + r * CELL_SIZE
                val = self.grid[r][c]
                if val == 1:
                    pygame.draw.rect(surface, COLOR_WALL, (px + 1, py + 1, CELL_SIZE - 2, CELL_SIZE - 2), border_radius=4)
                elif val == 2:
                    pygame.draw.circle(surface, COLOR_PELLET, (px + CELL_SIZE // 2, py + CELL_SIZE // 2), 3)
