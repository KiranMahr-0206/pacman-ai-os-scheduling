import time
from bonus_ball import BonusBall
from red_ball import RedBall


class PowerupManager:
    # coordinating golden bonus ball and red ghost summoning ball events
    def __init__(self):
        self.bonus_ball = BonusBall()
        self.red_ball = RedBall()
        self.last_bonus_spawn = time.time()
        self.last_red_spawn = time.time()

    def update(self, maze, pacman, backend, scoreboard):
        # spawning timed collectibles and forwarding pickups to backend
        now = time.time()
        if not self.bonus_ball.active and now - self.last_bonus_spawn >= 12.0:
            self.bonus_ball.spawn(maze)
            self.last_bonus_spawn = now

        if not self.red_ball.active and now - self.last_red_spawn >= 18.0:
            self.red_ball.spawn(maze)
            self.last_red_spawn = now

        if self.bonus_ball.update(pacman):
            scoreboard.add_points(20)
            backend.send_powerup("BONUS")

        if self.red_ball.update(pacman):
            backend.send_powerup("RED")

    def draw(self, surface, offset_y=56):
        # drawing active power-up balls on the maze
        self.bonus_ball.draw(surface, offset_y)
        self.red_ball.draw(surface, offset_y)
