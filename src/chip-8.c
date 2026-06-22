#include <stdio.h>
#include <sys/stat.h>
#include <sys/types.h>
#include "chip-8.h"

int read_rom(char *filepath, struct Chip8 *chip8) {
    FILE *fp = fopen(filepath, "rb");

    if (fp == NULL) {
        perror("fopen");
        return -1;
    }

    int fd = fileno(fp);

    struct stat statbuf;

    if (fstat(fd, &statbuf) == -1) {
        perror("fstat");
        fclose(fp);
        return -1;
    }

    if ((statbuf.st_mode & S_IFMT) != S_IFREG) {
        fprintf(stderr, "Invalid ROM file\n");
        fclose(fp);
        return -1;
    }

    const off_t file_size = statbuf.st_size;

    if (file_size == 0 || file_size > 3584) {
        fprintf(stderr, "%s has invalid file size\n", filepath);
        fclose(fp);
        return -1;
    }

    printf("File size: %zu\n", file_size);

    size_t bytes_read = fread(chip8->memory + chip8->pc, sizeof(char), (size_t)file_size, fp);

    if (bytes_read != (size_t)file_size) {
        if (feof(fp) == 0) {
            fprintf(stderr, "Error while reading the ROM file\n");
            fclose(fp);
            return -1;
        }

        fprintf(stderr, "fread() has read less bytes from the ROM than expected\n");
    }

    fclose(fp);

    return 0;
}

int load_font(struct Chip8 *chip8) {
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
        chip8->memory[0x50 + i] = fonts[i];
    }

    return 0;
}

int chip8_cycle(struct Chip8 *chip8, struct Display *display, SDL_Renderer *renderer, SDL_Texture *texture) {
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
                    printf("00EE: Return from a subroutine\n");
                    break;

                default:
                    break;
            }
            break;

        case 0x1:
            chip8->pc = NNN;
            break;

        case 0x3:
            if (chip8->V[X] == NN) {
                chip8->pc += 2;
            }

            break;

        case 0x6:
            chip8->V[X] = NN;
            break;

        case 0x7:
            chip8->V[X] += NN;
            break;

        case 0xA:
            chip8->I = NNN;
            break;

        case 0xD:
            if (chip8->I + N > 4094) {
                fprintf(stderr, "Invalid draw opcode: %.4X\n", opcode);
                return 1;
            }

            chip8->V[0xF] = 0;

            uint8_t x = chip8->V[X] % 64;
            uint8_t y = chip8->V[Y] % 32;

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

                x = chip8->V[X] % 64;
            }

            if (update_display(display, renderer, texture) != 0) {
                return 2;
            }

            break;

        default:
            printf("Not interpreted at the moment\n");
            break;

    }

    if (chip8->pc % 1000 == 0) {
        printf("%hu\n", chip8->pc);
    }

    if (chip8->pc > 4094) {
        fprintf(stderr, "The program counter holds invalid memory address: %.4X\n", chip8->pc);
        return 1;
    }

    return 0;
}

int update_display(struct Display *display, SDL_Renderer *renderer, SDL_Texture *texture) {
    uint32_t pixels[2048];
    
    uint32_t bg_col = (uint32_t)display->bg_color[3] << 24 |
        (uint32_t)display->bg_color[0] << 16 |
        (uint32_t)display->bg_color[1] << 8 |
        (uint32_t)display->bg_color[2];

    uint32_t fg_col = (uint32_t)display->fg_color[3] << 24 |
        (uint32_t)display->fg_color[0] << 16 |
        (uint32_t)display->fg_color[1] << 8 |
        (uint32_t)display->fg_color[2];

    for (int i = 0; i < 2048; i++) {
        pixels[i] = display->buffer[i] ? fg_col : bg_col;
    }

    if (SDL_UpdateTexture(texture, NULL, pixels, 64 * sizeof(uint32_t)) != 0) {
        SDL_Log("update_display: %s\n", SDL_GetError());
        return -1;
    }

    if (SDL_RenderCopy(renderer, texture, NULL, NULL) != 0) {
        SDL_Log("update_display: %s\n", SDL_GetError());
        return -1;
    }

    return 0;
}

int clear_display(struct Display *display, SDL_Renderer *renderer) {
    SDL_SetRenderDrawColor(renderer,
                           display->bg_color[0],
                           display->bg_color[1],
                           display->bg_color[2],
                           display->bg_color[3]);

    SDL_RenderClear(renderer);

    for (int i = 0; i < 2048; i++) {
        display->buffer[i] = 0;
    }

    return 0;
}

int final_cleanup(SDL_Window *window, SDL_Renderer *renderer, SDL_Texture *texture) {
    SDL_DestroyTexture(texture);
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();

    return 0;
}
