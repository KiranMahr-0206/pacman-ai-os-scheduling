import pygame
from game import PacmanGame
from menu import Menu
from settings import WINDOW_HEIGHT, WINDOW_WIDTH


def main():
    # initializing display and font subsystems cleanly without requiring vmware audio
    pygame.display.init()
    pygame.font.init()
    screen = pygame.display.set_mode((WINDOW_WIDTH, WINDOW_HEIGHT))
    pygame.display.set_caption("")
    title_font = pygame.font.Font(None, 40)
    font = pygame.font.SysFont("DejaVu Sans Mono", 15) or pygame.font.Font(None, 22)

    clock = pygame.time.Clock()
    menu = Menu()
    running = True
    while running:
        clock.tick(30)
        for event in pygame.event.get():
            if event.type == pygame.QUIT:
                running = False
            else:
                selection = menu.handle_event(event)
                if selection is not None:
                    scheduler, num_ghosts = selection
                    game = PacmanGame(screen, font, scheduler, num_ghosts)
                    game.run()

        menu.draw(screen, title_font, font)
        pygame.display.flip()

    pygame.quit()


if __name__ == "__main__":
    main()
