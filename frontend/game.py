import pygame
from backend_connection import BackendConnection
from collision import check_ghost_collision, check_pellet_collision
from dashboard import Dashboard
from ghosts import GhostView
from maze import Maze
from pacman import PacMan
from powerups import PowerupManager
from scoreboard import Scoreboard
from settings import COLOR_BG, COLOR_TEXT, FPS, SCHEDULERS


class PacmanGame:
    # controlling main gameplay loop, input handling, and c backend sync
    def __init__(self, screen, font, scheduler="FCFS", num_ghosts=3):
        self.screen = screen
        self.font = font
        self.scheduler = scheduler
        self.num_ghosts = num_ghosts
        self.maze = Maze()
        self.pacman = PacMan()
        self.ghost_view = GhostView()
        self.scoreboard = Scoreboard()
        self.powerups = PowerupManager()
        self.dashboard = Dashboard()
        self.backend = BackendConnection()
        self.frame = 0
        self.paused = False

    def reset_round(self):
        # resetting board, player, and backend state for a fresh run
        self.maze = Maze()
        self.pacman = PacMan()
        self.scoreboard = Scoreboard()
        self.powerups = PowerupManager()
        self.frame = 0
        self.paused = False
        self.backend.close()
        init_res = self.backend.start(self.scheduler, self.num_ghosts, 3500 if self.num_ghosts <= 3 else 2600)
        self.dashboard.update(init_res)

    def run(self):
        # starting backend connection and executing frame loop
        init_res = self.backend.start(self.scheduler, self.num_ghosts, 3500 if self.num_ghosts <= 3 else 2600)
        self.dashboard.update(init_res)
        clock = pygame.time.Clock()
        running = True

        while running:
            dt_ms = clock.tick(FPS)
            for event in pygame.event.get():
                if event.type == pygame.QUIT:
                    running = False
                elif event.type == pygame.KEYDOWN:
                    if event.key == pygame.K_ESCAPE:
                        running = False
                    elif event.key == pygame.K_p:
                        self.paused = not self.paused
                    elif event.key == pygame.K_r:
                        self.reset_round()
                    elif event.key == pygame.K_UP or event.key == pygame.K_w:
                        self.pacman.set_desired_direction(0)
                    elif event.key == pygame.K_RIGHT or event.key == pygame.K_d:
                        self.pacman.set_desired_direction(1)
                    elif event.key == pygame.K_DOWN or event.key == pygame.K_s:
                        self.pacman.set_desired_direction(2)
                    elif event.key == pygame.K_LEFT or event.key == pygame.K_a:
                        self.pacman.set_desired_direction(3)
                    elif pygame.K_1 <= event.key <= pygame.K_6:
                        idx = event.key - pygame.K_1
                        self.scheduler = SCHEDULERS[idx]
                        self.backend.set_scheduler(self.scheduler)

            active_play = not self.paused and self.scoreboard.lives > 0 and self.maze.remaining_pellets() > 0
            if active_play:
                self.pacman.update(self.maze)
                pts = check_pellet_collision(self.maze, self.pacman)
                if pts > 0:
                    self.scoreboard.add_points(pts)
                self.powerups.update(self.maze, self.pacman, self.backend, self.scoreboard)

                res = self.backend.send_state(
                    self.frame,
                    self.pacman.x,
                    self.pacman.y,
                    self.pacman.dir,
                    self.pacman.prev_dir,
                    self.scoreboard.score,
                    dt_ms,
                )
                self.dashboard.update(res)
                self.ghost_view.update_from_backend(res.get("ghosts", []))

                if check_ghost_collision(self.pacman, res.get("ghosts", [])):
                    self.scoreboard.lose_life()
                    self.pacman = PacMan()

                self.frame += 1

            self.screen.fill(COLOR_BG)
            self.scoreboard.draw(self.screen, self.font, self.scheduler)
            self.maze.draw(self.screen)
            self.powerups.draw(self.screen)
            self.pacman.draw(self.screen)
            self.ghost_view.draw(self.screen)
            self.dashboard.draw(self.screen, self.font)

            if self.scoreboard.lives <= 0 or self.maze.remaining_pellets() <= 0:
                status = "MAZE CLEARED!" if self.maze.remaining_pellets() <= 0 else "GAME OVER!"
                msg = self.font.render(f"{status} Score: {self.scoreboard.score}  |  R: Restart  |  ESC: Menu", True, COLOR_TEXT)
                pygame.draw.rect(self.screen, (15, 23, 42), (40, 340, 570, 50), border_radius=8)
                self.screen.blit(msg, (60, 355))

            pygame.display.flip()

        self.backend.close()
