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

    Chip8 chip8 = {.pc = 0x200, .sp = 15};

    if (read_rom(filepath, &chip8)) {
        return 2;
    }

    load_font(&chip8);

    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO) != 0) {
        SDL_Log("Could not initialize SDL subsystems\n%s\n", SDL_GetError());
        return 3;
    }

    Display_State display = {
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
        SDL_Log("Failed to create SDL window\n%s\n", SDL_GetError());
        SDL_Quit();
        return 3;
    }

    SDL_Renderer *renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);

    if (renderer == NULL) {
        SDL_Log("Failed to create SDL renderer\n%s\n", SDL_GetError());
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 3;
    }

    SDL_RenderSetLogicalSize(renderer, display.width, display.height);

    /* SDL_SetRenderDrawColor(renderer, 
                           display.bg_color[0],
                           display.bg_color[1],
                           display.bg_color[2],
                           display.bg_color[3]);

    SDL_RenderClear(renderer); */

    while (1) {
        SDL_Event event;

        int iteration = 0;

        while (iteration < 17) {
            if (chip8_cycle(&chip8, &display, renderer)) {
                SDL_DestroyRenderer(renderer);
                SDL_DestroyWindow(window);
                SDL_Quit();
                return 0;
            }

            iteration++;
        }

        while (SDL_PollEvent(&event)) {
            switch (event.type) {
                case SDL_QUIT:
                    SDL_DestroyRenderer(renderer);
                    SDL_DestroyWindow(window);
                    SDL_Quit();
                    return 0;

                case SDL_WINDOWEVENT:
                if (event.window.event == SDL_WINDOWEVENT_EXPOSED ||
                    event.window.event == SDL_WINDOWEVENT_RESTORED ||
                    event.window.event == SDL_WINDOWEVENT_SIZE_CHANGED) {
                        update_display(&display, renderer);
                    }

                default:
                    break;
            }
        }

        SDL_RenderPresent(renderer);
        
    }

    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();

    return 0;
}
