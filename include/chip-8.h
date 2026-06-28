#ifndef CHIP_8_HEADER
#define CHIP_8_HEADER

#include "multimedia.h"

#define USAGE_ERROR 1
#define READ_ERROR 2
#define SDL2_ERROR 3
#define OPCODE_ERROR 4

struct Chip8 {
    uint16_t I;
    uint16_t pc;
    uint16_t stack[16];
    uint8_t memory[4096];
    uint8_t V[16];
    uint8_t key_pressed[16];
    uint8_t key_released[16];
    uint8_t delay_timer;
    uint8_t sound_timer;
    uint8_t sp;
};

enum Emulator_State {
    QUIT,
    RUNNING,
    PAUSED
};

int read_rom(char *filepath, struct Chip8 *chip8);

int load_font(struct Chip8 *chip8);

int chip8_cycle(struct Chip8 *chip8,
                struct Display_State *display,
                SDL_Renderer *renderer,
                SDL_Texture *texture);

int emulation_loop(struct Chip8 *chip8,
                   struct Display_State *display,
                   struct Media *media);

#endif
