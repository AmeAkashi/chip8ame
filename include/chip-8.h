#ifndef CHIP_8_HEADER
#define CHIP_8_HEADER

#include <stdint.h>
#include <SDL.h>

typedef struct {
    uint16_t I;
    uint16_t pc;
    uint16_t stack[16];
    uint8_t memory[4096];
    uint8_t V[16];
    uint8_t delay_timer;
    uint8_t sound_timer;
    uint8_t sp;
} Chip8;

typedef struct {
    int width;
    int height;
    int upscale_factor;
    uint8_t buffer[2048];
    Uint8 bg_color[4];
    Uint8 fg_color[4];
} Display_State;

int read_rom(char *filepath, Chip8 *chip8);

int load_font(Chip8 *chip8);

int chip8_cycle(Chip8 *chip8, Display_State *display, SDL_Renderer *renderer);

int update_display(Display_State *display, SDL_Renderer *renderer);

#endif
