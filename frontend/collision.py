def check_pellet_collision(maze, pacman):
    # checking and consuming pellet at pacman's tile
    if maze.grid[pacman.y][pacman.x] == 2:
        maze.grid[pacman.y][pacman.x] = 0
        return 10
    return 0


def check_ghost_collision(pacman, ghosts):
    # checking whether any active ghost occupies pacman's tile
    for g in ghosts:
        if g.get("x") == pacman.x and g.get("y") == pacman.y:
            return True
    return False
