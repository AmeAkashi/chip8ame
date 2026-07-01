#include <math.h>
#include "multimedia.h"

int initialize_SDL_context(struct Media *media,
                           struct Display_State *display,
                           struct Audio_State *state)
{
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO) != 0) {
        SDL_Log("Could not initialize SDL subsystems: %s\n", SDL_GetError());
        return -1;
    }

    media->window = SDL_CreateWindow("chip8ame",
                                          SDL_WINDOWPOS_CENTERED,
                                          SDL_WINDOWPOS_CENTERED,
                                          display->width * display->upscale_factor,
                                          display->height * display->upscale_factor,
                                          0);
    
    if (media->window == NULL) {
        SDL_Log("Failed to create SDL window: %s\n", SDL_GetError());
        SDL_Quit();
        return -1;
    }

    media->renderer = SDL_CreateRenderer(media->window, -1, SDL_RENDERER_ACCELERATED);

    if (media->renderer == NULL) {
        SDL_Log("Failed to create SDL renderer: %s\n", SDL_GetError());
        SDL_DestroyWindow(media->window);
        SDL_Quit();
        return -1;
    }

    SDL_RenderSetLogicalSize(media->renderer, display->width, display->height);

    media->texture = SDL_CreateTexture(media->renderer,
                                       SDL_PIXELFORMAT_ARGB8888,
                                       SDL_TEXTUREACCESS_STREAMING,
                                       display->width, display->height);

    if (media->texture == NULL) {
        SDL_Log("Failed to create SDL texture: %s\n", SDL_GetError());
        SDL_DestroyRenderer(media->renderer);
        SDL_DestroyWindow(media->window);
        SDL_Quit();
        return -1;
    }

    SDL_AudioSpec desired_spec = {
        .freq = 44100,
        .format = AUDIO_S16,
        .samples = 1024,
        .channels = 1,
        .callback = audio_callback,
        .userdata = state,
    };
    
    media->audio_device_id = SDL_OpenAudioDevice(NULL, 0, &desired_spec,
                                                &state->obtained_spec, 0);

    if (media->audio_device_id == 0) {
        SDL_Log("Failed to open audio device: %s\n", SDL_GetError());
        SDL_DestroyTexture(media->texture);
        SDL_DestroyRenderer(media->renderer);
        SDL_DestroyWindow(media->window);
        SDL_Quit();
        return -1;
    }

    return 0;
}

int update_display(struct Display_State *display,
                   SDL_Renderer *renderer,
                   SDL_Texture *texture)
{
    Uint32 pixels[DISPLAY_BUFFER_SIZE];
    
    for (int i = 0; i < DISPLAY_BUFFER_SIZE; i++) {
        pixels[i] = display->buffer[i] ? display->fg_color : display->bg_color;
    }

    if (SDL_UpdateTexture(texture, NULL, pixels, display->width * sizeof(Uint32)) != 0) {
        SDL_Log("update_display: %s\n", SDL_GetError());
        return -1;
    }

    if (SDL_RenderCopy(renderer, texture, NULL, NULL) != 0) {
        SDL_Log("update_display: %s\n", SDL_GetError());
        return -1;
    }

    return 0;
}

int clear_display(struct Display_State *display, SDL_Renderer *renderer)
{
    Uint8 a = display->bg_color >> 24 & 0xFF;
    Uint8 r = display->bg_color >> 16 & 0xFF;
    Uint8 g = display->bg_color >> 8 & 0xFF;
    Uint8 b = display->bg_color & 0xFF;

    SDL_SetRenderDrawColor(renderer, r, g, b, a);
    SDL_RenderClear(renderer);

    for (int i = 0; i < DISPLAY_BUFFER_SIZE; i++) {
        display->buffer[i] = 0;
    }

    return 0;
}

void audio_callback(void *userdata, Uint8 *stream, int len) {
    struct Audio_State *state = (struct Audio_State *)userdata;

    Sint16 *buffer = (Sint16 *)stream;
    int samples = len / sizeof(Sint16);

    double period = state->obtained_spec.freq / state->frequency;
    state->index = state->index % (int) period;

    for (int i = 0; i < samples; i++) {
        buffer[i] = (Sint16) (5000 * sin(2 * M_PI * (1 / period) * state->index));
        state->index++;
    }

}

int final_cleanup(struct Media *media)
{
    SDL_CloseAudioDevice(media->audio_device_id);
    SDL_DestroyTexture(media->texture);
    SDL_DestroyRenderer(media->renderer);
    SDL_DestroyWindow(media->window);
    SDL_Quit();

    return 0;
}
