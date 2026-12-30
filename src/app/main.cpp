
#define SDL_MAIN_HANDLED 1
#include "Game.h"
#include <SDL3/SDL_main.h>
#include <SDL3/SDL.h>
int main(int, char**) {
    Game game;
    if (!game.initialize()) {
        SDL_ShowSimpleMessageBox(
            SDL_MESSAGEBOX_ERROR,
            "Elemental Monster TD",
            "SDL2 initialization failed. Check that SDL2 is installed and available to CMake.",
            nullptr
        );
        return 1;
    }

    game.run();
    return 0;
}
