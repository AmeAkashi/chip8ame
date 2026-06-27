#ifndef MULTIMEDIA_HEADER
#define MULTIMEDIA_HEADER

#include <stdint.h>
#include <SDL.h>

#define LOGICAL_WIDTH 64
#define LOGICAL_HEIGHT 32
#define DISPLAY_BUFFER_SIZE LOGICAL_WIDTH * LOGICAL_HEIGHT

struct Media {
    SDL_Window *window;
    SDL_Renderer *renderer;
    SDL_Texture *texture;
};

struct Display_State {
    int width;
    int height;
    int upscale_factor;
    uint8_t buffer[DISPLAY_BUFFER_SIZE];
    Uint8 bg_color[4];
    Uint8 fg_color[4];
};

int initialize_SDL_context(struct Media *media, struct Display_State *display);

int update_display(struct Display_State *display,
                   SDL_Renderer *renderer,
                   SDL_Texture *texture);

int clear_display(struct Display_State *display, SDL_Renderer *renderer);

int final_cleanup(struct Media *media);

#endif
