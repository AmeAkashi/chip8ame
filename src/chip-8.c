#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <sys/stat.h>
#include <sys/types.h>
#include "chip-8.h"

int read_rom(char *filepath, struct Chip8 *chip8)
{
    FILE *fp = fopen(filepath, "rb");

    if (fp == NULL) {
        perror("fopen");
        return READ_ERROR;
    }

    int fd = fileno(fp);

    struct stat statbuf;

    if (fstat(fd, &statbuf) == -1) {
        perror("fstat");
        fclose(fp);
        return READ_ERROR;
    }

    if ((statbuf.st_mode & S_IFMT) != S_IFREG) {
        fprintf(stderr, "Invalid ROM file\n");
        fclose(fp);
        return READ_ERROR;
    }

    const off_t file_size = statbuf.st_size;

    if (file_size == 0 || file_size > 3584) {
        fprintf(stderr, "%s has invalid file size\n", filepath);
        fclose(fp);
        return READ_ERROR;
    }

    printf("File size: %zu\n", file_size);

    size_t bytes_read = fread(chip8->memory + chip8->pc,
                              sizeof(char), (size_t)file_size, fp);

    if (bytes_read != (size_t)file_size) {
        if (!feof(fp)) {
            fprintf(stderr, "Error while reading the ROM file\n");
            fclose(fp);
            return READ_ERROR;
        }

        fprintf(stderr, "fread() has read less bytes from the ROM than expected\n");
    }

    fclose(fp);

    return 0;
}

int load_font(struct Chip8 *chip8)
{
    uint8_t fonts[80] =
        {
            0xF0, 0x90, 0x90, 0x90, 0xF0,
            0x20, 0x60, 0x20, 0x20, 0x70,
            0xF0, 0x10, 0xF0, 0x80, 0xF0,
            0xF0, 0x10, 0xF0, 0x10, 0xF0,
            0x90, 0x90, 0xF0, 0x10, 0x10,
            0xF0, 0x80, 0xF0, 0x10, 0xF0,
            0xF0, 0x80, 0xF0, 0x90, 0xF0,
            0xF0, 0x10, 0x20, 0x40, 0x40,
            0xF0, 0x90, 0xF0, 0x90, 0xF0,
            0xF0, 0x90, 0xF0, 0x10, 0xF0,
            0xF0, 0x90, 0xF0, 0x90, 0x90,
            0xE0, 0x90, 0xE0, 0x90, 0xE0,
            0xF0, 0x80, 0x80, 0x80, 0xF0,
            0xE0, 0x90, 0x90, 0x90, 0xE0,
            0xF0, 0x80, 0xF0, 0x80, 0xF0,
            0xF0, 0x80, 0xF0, 0x80, 0x80
        };

    for (int i = 0; i < 80; i++) {
        chip8->memory[0x0 + i] = fonts[i];
    }

    return 0;
}

int chip8_cycle(struct Chip8 *chip8,
                struct Display_State *display,
                SDL_Renderer *renderer,
                SDL_Texture *texture)
{
    uint8_t temp_flag;

    uint16_t opcode = chip8->memory[chip8->pc];
    opcode = (opcode << 8) | chip8->memory[chip8->pc + 1];

    chip8->pc += 2;

    uint8_t X = (opcode >> 8) & 0xF;      // 2nd nibble of the opcode
    uint8_t Y = (opcode >> 4) & 0xF;      // 3rd nibble of the opcode
    uint8_t N = opcode & 0xF;             // 4th nibble of the opcode
    uint8_t NN = opcode & 0xFF;           // 3rd and 4th nibble of the opcode
    uint16_t NNN = opcode & 0xFFF;        // 2nd, 3rd and 4th nibble of the opcode

    switch ((opcode >> 12) & 0xF) {
        case 0x0:
            switch (NNN) {
                case 0x0E0:
                    clear_display(display, renderer);
                    break;

                case 0x0EE:
                    chip8->pc = chip8->stack[chip8->sp];
                    chip8->sp = (chip8->sp - 1) % 16;
                    break;

                default:
                    break;
            }
            break;

        case 0x1:
            chip8->pc = NNN;
            break;

        case 0x2:
            chip8->sp = (chip8->sp + 1) % 16;
            chip8->stack[chip8->sp] = chip8->pc;
            chip8->pc = NNN;
            break;

        case 0x3:
            if (chip8->V[X] == NN) {
                chip8->pc += 2;
            }

            break;

        case 0x4:
            if (chip8->V[X] != NN) {
                chip8->pc += 2;
            }
            break;

        case 0x5:
            if (chip8->V[X] == chip8->V[Y]) {
                chip8->pc += 2;
            }
            break;

        case 0x6:
            chip8->V[X] = NN;
            break;

        case 0x7:
            chip8->V[X] += NN;
            break;

        case 0x8:
            switch (N) {
                case 0x0:
                    chip8->V[X] = chip8->V[Y];
                    break;

                case 0x1:
                    chip8->V[X] |= chip8->V[Y];
                    break;

                case 0x2:
                    chip8->V[X] &= chip8->V[Y];
                    break;

                case 0x3:
                    chip8->V[X] ^= chip8->V[Y];
                    break;

                case 0x4:
                    temp_flag = 0;

                    if (chip8->V[X] > 255 - chip8->V[Y]) {
                        temp_flag = 1;
                    }

                    chip8->V[X] += chip8->V[Y];
                    chip8->V[0xF] = temp_flag;
                    break;

                case 0x5:
                    temp_flag = 1;

                    if (chip8->V[X] < chip8->V[Y]) {
                        temp_flag = 0;
                    }

                    chip8->V[X] -= chip8->V[Y];
                    chip8->V[0xF] = temp_flag;
                    break;

                case 0x6:
                    // This opcode has two different interpretations
                    // The second one needs to be implemented with
                    // giving the user the option to switch between the
                    // two modes during the start of the proram
                    temp_flag = chip8->V[X] & 1;
                    chip8->V[X] >>= 1;
                    chip8->V[0xF] = temp_flag;
                    break;

                case 0x7:
                    temp_flag = 1;

                    if (chip8->V[Y] < chip8->V[X]) {
                        temp_flag = 0;
                    }

                    chip8->V[X] = chip8->V[Y] - chip8->V[X];
                    chip8->V[0xF] = temp_flag;
                    break;

                case 0xE:
                    // This opcode has two different interpretations
                    // The second one needs to be implemented with
                    // giving the user the option to switch between the
                    // two modes during the start of the proram
                    temp_flag = (chip8->V[X] >> 7) & 1;
                    chip8->V[X] <<= 1;
                    chip8->V[0xF] = temp_flag;
                    break;

                default:
                    fprintf(stderr, "Invalid opcode %.4X at address 0x%.4X\n",
                            opcode, chip8->pc - 2);
                    return OPCODE_ERROR;
            }
            break;

        case 0x9:
            if (chip8->V[X] != chip8->V[Y]) {
                chip8->pc += 2;
            }
            break;

        case 0xA:
            chip8->I = NNN;
            break;

        case 0xB:
            chip8->pc = chip8->V[0x0] + NNN;
            break;
        
        case 0xC:
            srand(time(NULL));
            chip8->V[X] = (uint8_t)(rand() % 256) & NN;
            break;

        case 0xD:
            if (chip8->I + N > 4094) {
                fprintf(stderr, "Invalid draw opcode: %.4X\n", opcode);
                return OPCODE_ERROR;
            }

            uint8_t x = chip8->V[X] % display->width;
            uint8_t y = chip8->V[Y] % display->height;

            chip8->V[0xF] = 0;

            for (int i = 0; i < N; i++) {
                uint8_t sprite_row = chip8->memory[chip8->I + i];

                for (int j = 0; j < 8; j++) {
                    uint8_t sprite_pixel = (sprite_row >> (7-j)) & 1;
                    uint8_t *disp_pixel = &display->buffer[y * display->width + x];

                    if (*disp_pixel == 1 && sprite_pixel == 1) {
                        chip8->V[0xF] = 1;
                    }

                    *disp_pixel ^= sprite_pixel;

                    x++;

                    if (x >= display->width) {
                        break;
                    }
                }

                y++;

                if (y >= display->height) {
                    break;
                }

                x = chip8->V[X] % display->width;
            }

            if (update_display(display, renderer, texture)) {
                return SDL2_ERROR;
            }

            break;

        case 0xE:
            switch (NN) {
                case 0x9E:
                    if (chip8->key_pressed[chip8->V[X] & 0xF]) {
                        chip8->pc += 2;
                    }
                    break;

                case 0xA1:
                    if (!(chip8->key_pressed[chip8->V[X] & 0xF])) {
                        chip8->pc += 2;
                    }
                    break;

                default:
                    fprintf(stderr, "Invalid opcode %.4X at address 0x%.4X\n",
                            opcode, chip8->pc - 2);
                    return OPCODE_ERROR;
            }
            break;

        case 0xF:
            switch (NN) {
                case 0x07:
                    chip8->V[X] = chip8->delay_timer;
                    break;

                case 0x0A:
                    chip8->pc -= 2;

                    for (uint8_t i = 0; i < 16; i++) {
                        if (chip8->key_released[i]) {
                            chip8->V[X] = i;
                            chip8->pc += 2;
                            break;
                        }
                    }
                    break;

                case 0x15:
                    chip8->delay_timer = chip8->V[X];
                    break;

                case 0x18:
                    chip8->sound_timer = chip8->V[X];
                    break;

                case 0x1E:
                    chip8->I += chip8->V[X];
                    break;

                case 0x29:
                    chip8->I = 0x0 + (5 * (chip8->V[X] & 0xF));
                    break;

                case 0x33:
                    chip8->memory[chip8->I] = chip8->V[X] / 100;
                    chip8->memory[chip8->I + 1] = (chip8->V[X] / 10) % 10;
                    chip8->memory[chip8->I + 2] = chip8->V[X] % 10;
                    break;

                case 0x55:
                    for (uint8_t j = 0; j <= X; j++) {
                        chip8->memory[chip8->I + j] = chip8->V[j];
                    }
                    break;

                case 0x65:
                    for (uint8_t j = 0; j <= X; j++) {
                        chip8->V[j] = chip8->memory[chip8->I + j];
                    }
                    break;

                default:
                    fprintf(stderr, "Invalid opcode %.4X at address 0x%.4X\n",
                            opcode, chip8->pc - 2);
                    return OPCODE_ERROR;
            }
            break;

        default:
            fprintf(stderr, "Invalid opcode %.4X at address 0x%.4X\n",
                    opcode, chip8->pc - 2);
            return OPCODE_ERROR;

    }

    if (chip8->pc > 4094) {
        fprintf(stderr, "The program counter holds invalid memory address: %.4X\n",
                chip8->pc);
        return OPCODE_ERROR;
    }

    return 0;
}

int emulation_loop(struct Chip8 *chip8,
                   struct Display_State *display,
                   struct Media *media)
{
    enum Emulator_State emu_state = RUNNING;

    Uint64 current = SDL_GetPerformanceCounter();
    Uint64 prev = 0;

    while (emu_state != QUIT) {
        SDL_Event event;

        for (int i = 0; i < 16; i++) {
            chip8->key_released[i] = 0;
        }

        while (SDL_PollEvent(&event)) {
            switch (event.type) {
                case SDL_QUIT:
                    emu_state = QUIT;
                    return 0;

                case SDL_WINDOWEVENT:
                    if (event.window.event == SDL_WINDOWEVENT_EXPOSED ||
                        event.window.event == SDL_WINDOWEVENT_RESTORED ||
                        event.window.event == SDL_WINDOWEVENT_SIZE_CHANGED) {
                        if (update_display(display, media->renderer,
                                           media->texture)) {
                            return SDL2_ERROR;
                        }
                    }
                    break;

                case SDL_KEYDOWN:
                    switch (event.key.keysym.scancode) {
                        case SDL_SCANCODE_1:
                            chip8->key_pressed[0x1] = 1;
                            break;

                        case SDL_SCANCODE_2:
                            chip8->key_pressed[0x2] = 1;
                            break;

                        case SDL_SCANCODE_3:
                            chip8->key_pressed[0x3] = 1;
                            break;

                        case SDL_SCANCODE_4:
                            chip8->key_pressed[0xC] = 1;
                            break;

                        case SDL_SCANCODE_Q:
                            chip8->key_pressed[0x4] = 1;
                            break;

                        case SDL_SCANCODE_W:
                            chip8->key_pressed[0x5] = 1;
                            break;

                        case SDL_SCANCODE_E:
                            chip8->key_pressed[0x6] = 1;
                            break;

                        case SDL_SCANCODE_R:
                            chip8->key_pressed[0xD] = 1;
                            break;

                        case SDL_SCANCODE_A:
                            chip8->key_pressed[0x7] = 1;
                            break;

                        case SDL_SCANCODE_S:
                            chip8->key_pressed[0x8] = 1;
                            break;

                        case SDL_SCANCODE_D:
                            chip8->key_pressed[0x9] = 1;
                            break;

                        case SDL_SCANCODE_F:
                            chip8->key_pressed[0xE] = 1;
                            break;

                        case SDL_SCANCODE_Z:
                            chip8->key_pressed[0xA] = 1;
                            break;

                        case SDL_SCANCODE_X:
                            chip8->key_pressed[0x0] = 1;
                            break;

                        case SDL_SCANCODE_C:
                            chip8->key_pressed[0xB] = 1;
                            break;

                        case SDL_SCANCODE_V:
                            chip8->key_pressed[0xF] = 1;
                            break;

                        default:
                            break;
                    }
                    break;

                case SDL_KEYUP:
                    switch (event.key.keysym.scancode) {
                        case SDL_SCANCODE_1:
                            chip8->key_pressed[0x1] = 0;
                            chip8->key_released[0x1] = 1;
                            break;

                        case SDL_SCANCODE_2:
                            chip8->key_pressed[0x2] = 0;
                            chip8->key_released[0x2] = 1;
                            break;

                        case SDL_SCANCODE_3:
                            chip8->key_pressed[0x3] = 0;
                            chip8->key_released[0x3] = 1;
                            break;

                        case SDL_SCANCODE_4:
                            chip8->key_pressed[0xC] = 0;
                            chip8->key_released[0xC] = 1;
                            break;

                        case SDL_SCANCODE_Q:
                            chip8->key_pressed[0x4] = 0;
                            chip8->key_released[0x4] = 1;
                            break;

                        case SDL_SCANCODE_W:
                            chip8->key_pressed[0x5] = 0;
                            chip8->key_released[0x5] = 1;
                            break;

                        case SDL_SCANCODE_E:
                            chip8->key_pressed[0x6] = 0;
                            chip8->key_released[0x6] = 1;
                            break;

                        case SDL_SCANCODE_R:
                            chip8->key_pressed[0xD] = 0;
                            chip8->key_released[0xD] = 1;
                            break;

                        case SDL_SCANCODE_A:
                            chip8->key_pressed[0x7] = 0;
                            chip8->key_released[0x7] = 1;
                            break;

                        case SDL_SCANCODE_S:
                            chip8->key_pressed[0x8] = 0;
                            chip8->key_released[0x8] = 1;
                            break;

                        case SDL_SCANCODE_D:
                            chip8->key_pressed[0x9] = 0;
                            chip8->key_released[0x9] = 1;
                            break;

                        case SDL_SCANCODE_F:
                            chip8->key_pressed[0xE] = 0;
                            chip8->key_released[0xE] = 1;
                            break;

                        case SDL_SCANCODE_Z:
                            chip8->key_pressed[0xA] = 0;
                            chip8->key_released[0xA] = 1;
                            break;

                        case SDL_SCANCODE_X:
                            chip8->key_pressed[0x0] = 0;
                            chip8->key_released[0x0] = 1;
                            break;

                        case SDL_SCANCODE_C:
                            chip8->key_pressed[0xB] = 0;
                            chip8->key_released[0xB] = 1;
                            break;

                        case SDL_SCANCODE_V:
                            chip8->key_pressed[0xF] = 0;
                            chip8->key_released[0xF] = 1;
                            break;

                        case SDL_SCANCODE_SPACE:
                            emu_state = emu_state == PAUSED ? RUNNING : PAUSED;
                            break;

                        default:
                            break;
                    }
                    break;

                default:
                    break;
            }
        }

        int iteration = 0;

        if (emu_state != PAUSED) {
            while (iteration < 16) {
                int result = chip8_cycle(chip8, display, media->renderer,
                                         media->texture);
                if (result) {
                    return result;
                }

                iteration++;
            }
        }

        prev = current;
        current = SDL_GetPerformanceCounter();
        double delta = (double)(current - prev) * 1000 /
            (double)SDL_GetPerformanceFrequency();

        if (delta < 16.667) {
            SDL_Delay(16.667 - delta);
        }

        if (chip8->delay_timer > 0) {
            chip8->delay_timer--;
        }

        if (chip8->sound_timer > 0) {
            SDL_PauseAudioDevice(media->audio_device_id, 0);
            chip8->sound_timer--;
        } else {
            SDL_PauseAudioDevice(media->audio_device_id, 1);
        }

        SDL_RenderPresent(media->renderer);
        
        current = SDL_GetPerformanceCounter();
        delta = (double)(current - prev) * 1000 /
            (double)SDL_GetPerformanceFrequency();
        
        double fps = 1000/delta;
        
        printf("FPS: %.2f\n", fps);
    }

    return 0;
}
