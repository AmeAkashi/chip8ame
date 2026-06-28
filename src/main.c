#include <stdio.h>
#include "chip-8.h"

int main(int argc, char *argv[])
{
    if (argc != 2) {
        fprintf(stderr, "%s takes exactly one argument\n", argv[0]);
        return USAGE_ERROR;
    }

    char *filepath = argv[1];

    printf("The filepath entered is: %s\n", filepath);

    struct Chip8 chip8 = {.pc = 0x200, .sp = 15};

    if (read_rom(filepath, &chip8) != 0) {
        return READ_ERROR;
    }

    load_font(&chip8);

    struct Media media;

    struct Display_State display = {
        .buffer = {0},
        .width = LOGICAL_WIDTH,
        .height = LOGICAL_HEIGHT,
        .upscale_factor = 15,
        .bg_color = {0x00, 0x00, 0x00, 0x00},
        .fg_color = {0x7F, 0x6D, 0xDB, 0xFF}
    };

    if (initialize_SDL_context(&media, &display) != 0) {
        return SDL2_ERROR;
    }

    int result = emulation_loop(&chip8, &display, &media);

    final_cleanup(&media);

    return result;
}
