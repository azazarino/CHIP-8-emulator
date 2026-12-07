#include <SDL3/SDL.h>
#include <stdio.h>

#include "chip8.h"

static int chip8_key_for_sdl_key(SDL_Keycode keycode)
{
    switch (keycode) {
        case SDLK_1: return 0x1;
        case SDLK_2: return 0x2;
        case SDLK_3: return 0x3;
        case SDLK_4: return 0xC;
        case SDLK_Q: return 0x4;
        case SDLK_W: return 0x5;
        case SDLK_E: return 0x6;
        case SDLK_R: return 0xD;
        case SDLK_A: return 0x7;
        case SDLK_S: return 0x8;
        case SDLK_D: return 0x9;
        case SDLK_F: return 0xE;
        case SDLK_Z: return 0xA;
        case SDLK_X: return 0x0;
        case SDLK_C: return 0xB;
        case SDLK_V: return 0xF;
        default: return -1;
    }
}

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
    const double cpu_cycle_interval = 1.0 / 700.0;
    const double timer_tick_interval = 1.0 / 60.0;
    double cpu_accumulator = 0.0;
    double timer_accumulator = 0.0;
    Uint64 performance_frequency = SDL_GetPerformanceFrequency();
    Uint64 previous_counter = SDL_GetPerformanceCounter();

    if (performance_frequency == 0) {
        fprintf(stderr, "SDL performance counter frequency is zero\n");
        SDL_DestroyRenderer(renderer);
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }

    while (running) {
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_EVENT_QUIT ||
                (event.type == SDL_EVENT_KEY_DOWN &&
                 event.key.key == SDLK_ESCAPE)) {
                running = 0;
            } else if (event.type == SDL_EVENT_KEY_DOWN ||
                       event.type == SDL_EVENT_KEY_UP) {
                int key = chip8_key_for_sdl_key(event.key.key);
                if (key >= 0) {
                    chip8.key[key] = event.type == SDL_EVENT_KEY_DOWN;
                }
            } else if (event.type == SDL_EVENT_WINDOW_FOCUS_LOST) {
                for (int key = 0; key < 16; ++key) {
                    chip8.key[key] = 0;
                }
            }
        }

        Uint64 current_counter = SDL_GetPerformanceCounter();
        double elapsed = (double)(current_counter - previous_counter) /
                         (double)performance_frequency;
        previous_counter = current_counter;

        if (elapsed > 0.25) {
            elapsed = 0.25;
        }
        cpu_accumulator += elapsed;
        timer_accumulator += elapsed;

        while (cpu_accumulator >= cpu_cycle_interval) {
            emulate_cycle(&chip8);
            cpu_accumulator -= cpu_cycle_interval;
        }

        while (timer_accumulator >= timer_tick_interval) {
            chip8_tick_timers(&chip8);
            timer_accumulator -= timer_tick_interval;
        }

        if (!SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255) ||
            !SDL_RenderClear(renderer)) {
            fprintf(stderr, "Rendering failed: %s\n", SDL_GetError());
            exit_code = 1;
            running = 0;
            continue;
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
