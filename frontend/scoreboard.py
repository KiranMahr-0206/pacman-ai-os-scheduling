import pygame
from settings import COLOR_TEXT, COLOR_MUTED


class Scoreboard:
    # tracking player score, remaining lives, and pellet progress
    def __init__(self, lives=3):
        self.score = 0
        self.lives = lives
        self.pellets_eaten = 0

    def add_points(self, points):
        # incrementing score when pellets or bonus balls are collected
        self.score += points

    def lose_life(self):
        # decrementing remaining lives after a ghost collision
        self.lives = max(0, self.lives - 1)

    def draw(self, surface, font, scheduler_name):
        # rendering top score, lives, and active scheduler bar
        text = f"Score: {self.score}   |   Lives: {self.lives}   |   Scheduler: {scheduler_name}"
        rendered = font.render(text, True, COLOR_TEXT)
        surface.blit(rendered, (16, 16))
        hint = font.render("Keys 1-6: Switch Scheduler  |  P: Pause  |  ESC: Menu", True, COLOR_MUTED)
        surface.blit(hint, (450, 16))
