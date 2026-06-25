#ifndef CHIP_8_HEADER
#define CHIP_8_HEADER

#include <stdint.h>
#include <SDL.h>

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

struct Display_State {
    int width;
    int height;
    int upscale_factor;
    uint8_t buffer[2048];
    Uint8 bg_color[4];
    Uint8 fg_color[4];
};

enum Emulator_State {
    QUIT,
    RUNNING,
    PAUSED
};

int read_rom(char *filepath, struct Chip8 *chip8);

int load_font(struct Chip8 *chip8);

int chip8_cycle(struct Chip8 *chip8, struct Display_State *display, SDL_Renderer *renderer, SDL_Texture *texture);

int update_display(struct Display_State *display, SDL_Renderer *renderer, SDL_Texture *texture);

int clear_display(struct Display_State *display, SDL_Renderer *renderer);

int final_cleanup(SDL_Window *window, SDL_Renderer *renderer, SDL_Texture *texture);

#endif
