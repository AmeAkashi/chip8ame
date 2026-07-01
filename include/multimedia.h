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
    SDL_AudioDeviceID audio_device_id;
};

struct Display_State {
    Uint32 bg_color;
    Uint32 fg_color;
    uint16_t width;
    uint16_t height;
    uint16_t upscale_factor;
    uint8_t buffer[DISPLAY_BUFFER_SIZE];
};

struct Audio_State {
    SDL_AudioSpec obtained_spec;
    double frequency;
    int index;
};

int initialize_SDL_context(struct Media *media,
                           struct Display_State *display,
                           struct Audio_State *state);

int update_display(struct Display_State *display,
                   SDL_Renderer *renderer,
                   SDL_Texture *texture);

int clear_display(struct Display_State *display, SDL_Renderer *renderer);

void audio_callback(void *userdata, Uint8 *stream, int len);

int final_cleanup(struct Media *media);

#endif
