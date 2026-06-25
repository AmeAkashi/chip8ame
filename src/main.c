#include <stdio.h>
#include <SDL.h>
#include "chip-8.h"

int main(int argc, char *argv[])
{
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

    struct Display_State display = {
        .buffer = {0},
        .width = 64,
        .height = 32,
        .upscale_factor = 15,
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

    SDL_Renderer *renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED);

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

    Uint64 current = SDL_GetPerformanceCounter();
    Uint64 prev = 0;

    while (emu_state != QUIT) {
        SDL_Event event;

        int iteration = 0;

        for (int i = 0; i < 16; i++) {
            chip8.key_released[i] = 0;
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

                case SDL_KEYDOWN:
                    switch (event.key.keysym.scancode) {
                        case SDL_SCANCODE_1:
                            chip8.key_pressed[0x1] = 1;
                            break;

                        case SDL_SCANCODE_2:
                            chip8.key_pressed[0x2] = 1;
                            break;

                        case SDL_SCANCODE_3:
                            chip8.key_pressed[0x3] = 1;
                            break;

                        case SDL_SCANCODE_4:
                            chip8.key_pressed[0xC] = 1;
                            break;

                        case SDL_SCANCODE_Q:
                            chip8.key_pressed[0x4] = 1;
                            break;

                        case SDL_SCANCODE_W:
                            chip8.key_pressed[0x5] = 1;
                            break;

                        case SDL_SCANCODE_E:
                            chip8.key_pressed[0x6] = 1;
                            break;

                        case SDL_SCANCODE_R:
                            chip8.key_pressed[0xD] = 1;
                            break;

                        case SDL_SCANCODE_A:
                            chip8.key_pressed[0x7] = 1;
                            break;

                        case SDL_SCANCODE_S:
                            chip8.key_pressed[0x8] = 1;
                            break;

                        case SDL_SCANCODE_D:
                            chip8.key_pressed[0x9] = 1;
                            break;

                        case SDL_SCANCODE_F:
                            chip8.key_pressed[0xE] = 1;
                            break;

                        case SDL_SCANCODE_Z:
                            chip8.key_pressed[0xA] = 1;
                            break;

                        case SDL_SCANCODE_X:
                            chip8.key_pressed[0x0] = 1;
                            break;

                        case SDL_SCANCODE_C:
                            chip8.key_pressed[0xB] = 1;
                            break;

                        case SDL_SCANCODE_V:
                            chip8.key_pressed[0xF] = 1;
                            break;

                        default:
                            break;
                    }
                    break;

                case SDL_KEYUP:
                    switch (event.key.keysym.scancode) {
                        case SDL_SCANCODE_1:
                            chip8.key_pressed[0x1] = 0;
                            chip8.key_released[0x1] = 1;
                            break;

                        case SDL_SCANCODE_2:
                            chip8.key_pressed[0x2] = 0;
                            chip8.key_released[0x2] = 1;
                            break;

                        case SDL_SCANCODE_3:
                            chip8.key_pressed[0x3] = 0;
                            chip8.key_released[0x3] = 1;
                            break;

                        case SDL_SCANCODE_4:
                            chip8.key_pressed[0xC] = 0;
                            chip8.key_released[0xC] = 1;
                            break;

                        case SDL_SCANCODE_Q:
                            chip8.key_pressed[0x4] = 0;
                            chip8.key_released[0x4] = 1;
                            break;

                        case SDL_SCANCODE_W:
                            chip8.key_pressed[0x5] = 0;
                            chip8.key_released[0x5] = 1;
                            break;

                        case SDL_SCANCODE_E:
                            chip8.key_pressed[0x6] = 0;
                            chip8.key_released[0x6] = 1;
                            break;

                        case SDL_SCANCODE_R:
                            chip8.key_pressed[0xD] = 0;
                            chip8.key_released[0xD] = 1;
                            break;

                        case SDL_SCANCODE_A:
                            chip8.key_pressed[0x7] = 0;
                            chip8.key_released[0x7] = 1;
                            break;

                        case SDL_SCANCODE_S:
                            chip8.key_pressed[0x8] = 0;
                            chip8.key_released[0x8] = 1;
                            break;

                        case SDL_SCANCODE_D:
                            chip8.key_pressed[0x9] = 0;
                            chip8.key_released[0x9] = 1;
                            break;

                        case SDL_SCANCODE_F:
                            chip8.key_pressed[0xE] = 0;
                            chip8.key_released[0xE] = 1;
                            break;

                        case SDL_SCANCODE_Z:
                            chip8.key_pressed[0xA] = 0;
                            chip8.key_released[0xA] = 1;
                            break;

                        case SDL_SCANCODE_X:
                            chip8.key_pressed[0x0] = 0;
                            chip8.key_released[0x0] = 1;
                            break;

                        case SDL_SCANCODE_C:
                            chip8.key_pressed[0xB] = 0;
                            chip8.key_released[0xB] = 1;
                            break;

                        case SDL_SCANCODE_V:
                            chip8.key_pressed[0xF] = 0;
                            chip8.key_released[0xF] = 1;
                            break;

                        default:
                            break;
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

        while (iteration < 16) {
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

        prev = current;
        current = SDL_GetPerformanceCounter();
        double delta = (double)(current - prev) * 1000/ (double)SDL_GetPerformanceFrequency();

        SDL_Delay(16.667 - delta);

        if (chip8.delay_timer > 0) {
            chip8.delay_timer--;
        }

        if (chip8.sound_timer > 0) {
            chip8.sound_timer--;
        }

        SDL_RenderPresent(renderer);
        
        current = SDL_GetPerformanceCounter();
        delta = (double)(current - prev) * 1000 / (double)SDL_GetPerformanceFrequency();
        double fps = 1000/delta;
        
        printf("FPS: %.2f\n", fps);
    }

    final_cleanup(window, renderer, texture);

    return 0;
}
