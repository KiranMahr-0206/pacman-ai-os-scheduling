import pygame
from settings import CELL_SIZE, GHOST_COLORS


class GhostView:
    # rendering ghost entities based purely on backend coordinates
    def __init__(self):
        self.ghosts = []

    def update_from_backend(self, backend_ghosts):
        # syncing displayed ghosts with backend scheduler output
        self.ghosts = backend_ghosts or []

    def draw(self, surface, offset_y=56):
        # drawing each active ghost and highlighting temporary summoned ghosts
        for g in self.ghosts:
            gid = g.get("id", 0)
            gx = g.get("x", 12)
            gy = g.get("y", 10)
            is_temp = g.get("temp", False)
            color = GHOST_COLORS[gid % len(GHOST_COLORS)]

            cx = gx * CELL_SIZE + CELL_SIZE // 2
            cy = offset_y + gy * CELL_SIZE + CELL_SIZE // 2
            r = CELL_SIZE // 2 - 2

            pygame.draw.circle(surface, color, (cx, cy - 2), r)
            pygame.draw.rect(surface, color, (cx - r, cy - 2, r * 2, r))
            if is_temp:
                pygame.draw.circle(surface, (255, 255, 255), (cx, cy), r + 2, 2)

            pygame.draw.circle(surface, (255, 255, 255), (cx - 4, cy - 3), 3)
            pygame.draw.circle(surface, (255, 255, 255), (cx + 4, cy - 3), 3)
            pygame.draw.circle(surface, (15, 23, 42), (cx - 4, cy - 3), 1)
            pygame.draw.circle(surface, (15, 23, 42), (cx + 4, cy - 3), 1)
