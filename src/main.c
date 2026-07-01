#include <stdio.h>
#include "chip-8.h"

int main(int argc, char *argv[])
{
    if (argc != 2) {
        fprintf(stderr, "Usage: %s PATHNAME\n", argv[0]);
        return USAGE_ERROR;
    }

    char *filepath = argv[1];

    struct Chip8 chip8 = {.pc = 0x200, .sp = 15};

    if (read_rom(filepath, &chip8)) {
        return READ_ERROR;
    }

    load_font(&chip8);

    struct Media media;

    struct Display_State display = {
        .buffer = {0},
        .width = LOGICAL_WIDTH,
        .height = LOGICAL_HEIGHT,
        .upscale_factor = 15,
        .bg_color = 0x00000000,        // ARGB8888 format
        .fg_color = 0xFF7F6DDB,        // ARGB8888 format
    };

    
    struct Audio_State state;
    state.frequency = 440;
    state.index = 0;

    if (initialize_SDL_context(&media, &display, &state)) {
        return SDL2_ERROR;
    }

    int result = emulation_loop(&chip8, &display, &media);

    final_cleanup(&media);

    return result;
}
