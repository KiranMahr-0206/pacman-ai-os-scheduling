import pygame
from settings import COLOR_BG, COLOR_TEXT, COLOR_MUTED, SCHEDULERS


class Menu:
    # displaying scheduler selection menu before gameplay starts
    def __init__(self):
        self.selected_index = 0
        self.num_ghosts = 3

    def handle_event(self, event):
        # navigating scheduler choices and starting gameplay
        if event.type != pygame.KEYDOWN:
            return None
        if event.key == pygame.K_UP:
            self.selected_index = (self.selected_index - 1) % len(SCHEDULERS)
        elif event.key == pygame.K_DOWN:
            self.selected_index = (self.selected_index + 1) % len(SCHEDULERS)
        elif event.key == pygame.K_LEFT:
            self.num_ghosts = max(1, self.num_ghosts - 1)
        elif event.key == pygame.K_RIGHT:
            self.num_ghosts = min(6, self.num_ghosts + 1)
        elif event.key == pygame.K_RETURN:
            return (SCHEDULERS[self.selected_index], self.num_ghosts)
        return None

    def draw(self, surface, title_font, font):
        # rendering clean menu options and keyboard controls
        surface.fill(COLOR_BG)
        title = title_font.render("PACMAN", True, COLOR_TEXT)
        surface.blit(title, (80, 60))

        sub = font.render("Select Scheduling Algorithm (Up/Down) and Ghosts (Left/Right):", True, COLOR_MUTED)
        surface.blit(sub, (80, 120))

        for i, sched in enumerate(SCHEDULERS):
            prefix = "> " if i == self.selected_index else "  "
            color = (250, 204, 21) if i == self.selected_index else COLOR_TEXT
            item = font.render(f"{prefix}{i + 1}. {sched}", True, color)
            surface.blit(item, (100, 170 + i * 38))

        ghost_txt = font.render(f"Active Ghosts: {self.num_ghosts}  (3=Normal, 6=Heavy, 1=Boundary)", True, COLOR_TEXT)
        surface.blit(ghost_txt, (100, 420))

        start_txt = font.render("Press ENTER to Start Game", True, (52, 211, 153))
        surface.blit(start_txt, (100, 475))
