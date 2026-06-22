#include <stdio.h>
#include <SDL.h>
#include "chip-8.h"

int main(int argc, char *argv[]) {
    if (argc != 2) {
        fprintf(stderr, "%s takes exactly one argument\n", argv[0]);
        return 1;
    }

    char *filepath = argv[1];

    printf("The filepath entered is: %s\n", filepath);

    struct Chip8 chip8 = {.pc = 0x200, .sp = 15};

    if (read_rom(filepath, &chip8)) {
        return 2;
    }

    load_font(&chip8);

    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO) != 0) {
        SDL_Log("Could not initialize SDL subsystems: %s\n", SDL_GetError());
        return 3;
    }

    struct Display display = {
        .buffer = {0},
        .width = 64,
        .height = 32,
        .upscale_factor = 10,
        .bg_color = {0x00, 0x00, 0x00, 0x00},
        .fg_color = {0x7F, 0x6D, 0xDB, 0xFF}
    };

    SDL_Window *window = SDL_CreateWindow("chip8ame",
                                          SDL_WINDOWPOS_CENTERED,
                                          SDL_WINDOWPOS_CENTERED,
                                          display.width * display.upscale_factor,
                                          display.height * display.upscale_factor,
                                          0);
    
    if (window == NULL) {
        SDL_Log("Failed to create SDL window: %s\n", SDL_GetError());
        SDL_Quit();
        return 3;
    }

    SDL_Renderer *renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);

    if (renderer == NULL) {
        SDL_Log("Failed to create SDL renderer: %s\n", SDL_GetError());
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 3;
    }

    SDL_RenderSetLogicalSize(renderer, display.width, display.height);

    SDL_Texture *texture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING, display.width, display.height);

    if (texture == NULL) {
        SDL_Log("Failed to create SDL texture: %s\n", SDL_GetError());
        SDL_DestroyRenderer(renderer);
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 3;
    }

    enum Emulator_State emu_state = RUNNING;

    while (emu_state != QUIT) {
        SDL_Event event;

        int iteration = 0;

        while (iteration < 17) {
            int result = chip8_cycle(&chip8, &display, renderer, texture);
            if (result == 1) {
                final_cleanup(window, renderer, texture);
                return 4;
            }

            if (result == 2) {
                final_cleanup(window, renderer, texture);
                return 3;
            }

            iteration++;
        }

        while (SDL_PollEvent(&event)) {
            switch (event.type) {
                case SDL_QUIT:
                    emu_state = QUIT;
                    break;

                case SDL_WINDOWEVENT:
                    if (event.window.event == SDL_WINDOWEVENT_EXPOSED ||
                        event.window.event == SDL_WINDOWEVENT_RESTORED ||
                        event.window.event == SDL_WINDOWEVENT_SIZE_CHANGED) {
                        if (update_display(&display, renderer, texture) != 0) {
                            final_cleanup(window, renderer, texture);
                            return 3;
                        }
                    }
                    break;

                default:
                    break;
            }

            if (emu_state == QUIT) {
                break;
            }
        }

        if (emu_state == QUIT) {
            break;
        }

        SDL_RenderPresent(renderer);
        
    }

    final_cleanup(window, renderer, texture);

    return 0;
}
