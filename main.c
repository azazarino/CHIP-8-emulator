#include <SDL3/SDL.h>
#include <stdio.h>

#include "chip8.h"

int main(int argc, char **argv)
{
    if (argc < 2) {
        fprintf(stderr, "Usage: %s <rom>\n", argv[0]);
        return 1;
    }

    Chip8 chip8 = {0};
    initialize_chip8(&chip8);
    if (load_program(&chip8, argv[1]) != 0) {
        return 1;
    }

    if (!SDL_Init(SDL_INIT_VIDEO)) {
        fprintf(stderr, "SDL_Init failed: %s\n", SDL_GetError());
        return 1;
    }

    SDL_Window *window = SDL_CreateWindow(
        "CHIP-8 Emulator",
        640,
        320,
        SDL_WINDOW_RESIZABLE
    );
    if (window == NULL) {
        fprintf(stderr, "SDL_CreateWindow failed: %s\n", SDL_GetError());
        SDL_Quit();
        return 1;
    }

    SDL_Renderer *renderer = SDL_CreateRenderer(window, NULL);
    if (renderer == NULL) {
        fprintf(stderr, "SDL_CreateRenderer failed: %s\n", SDL_GetError());
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }

    int running = 1;
    int exit_code = 0;
    SDL_Event event;

    while (running) {
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_EVENT_QUIT ||
                (event.type == SDL_EVENT_KEY_DOWN &&
                 event.key.key == SDLK_ESCAPE)) {
                running = 0;
            }
        }

        if (!SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255) ||
            !SDL_RenderClear(renderer)) {
            fprintf(stderr, "Rendering failed: %s\n", SDL_GetError());
            exit_code = 1;
            running = 0;
            continue;
        }

        for (int i = 0; i < 30; ++i) {
            emulate_cycle(&chip8);
        }

        if (!SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255)) {
            fprintf(stderr, "Rendering failed: %s\n", SDL_GetError());
            exit_code = 1;
            running = 0;
            continue;
        }

        for (int y = 0; y < 32 && running; ++y) {
            for (int x = 0; x < 64; ++x) {
                if (chip8.gfx[y * 64 + x]) {
                    SDL_FRect pixel = {
                        (float)(x * 10),
                        (float)(y * 10),
                        10.0f,
                        10.0f
                    };
                    if (!SDL_RenderFillRect(renderer, &pixel)) {
                        fprintf(stderr, "Rendering failed: %s\n", SDL_GetError());
                        exit_code = 1;
                        running = 0;
                        break;
                    }
                }
            }
        }

        SDL_RenderPresent(renderer);
        SDL_Delay(16);
    }

    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return exit_code;
}
