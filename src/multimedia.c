#include "multimedia.h"

int initialize_SDL_context(struct Media *media, struct Display_State *display)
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

    return 0;
}

int update_display(struct Display_State *display,
                   SDL_Renderer *renderer,
                   SDL_Texture *texture)
{
    Uint32 pixels[DISPLAY_BUFFER_SIZE];
    
    Uint32 bg_col = (Uint32)display->bg_color[3] << 24 |
        (Uint32)display->bg_color[0] << 16 |
        (Uint32)display->bg_color[1] << 8 |
        (Uint32)display->bg_color[2];

    Uint32 fg_col = (Uint32)display->fg_color[3] << 24 |
        (Uint32)display->fg_color[0] << 16 |
        (Uint32)display->fg_color[1] << 8 |
        (Uint32)display->fg_color[2];

    for (int i = 0; i < DISPLAY_BUFFER_SIZE; i++) {
        pixels[i] = display->buffer[i] ? fg_col : bg_col;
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
    SDL_SetRenderDrawColor(renderer,
                           display->bg_color[0],
                           display->bg_color[1],
                           display->bg_color[2],
                           display->bg_color[3]);

    SDL_RenderClear(renderer);

    for (int i = 0; i < DISPLAY_BUFFER_SIZE; i++) {
        display->buffer[i] = 0;
    }

    return 0;
}

int final_cleanup(struct Media *media)
{
    SDL_DestroyTexture(media->texture);
    SDL_DestroyRenderer(media->renderer);
    SDL_DestroyWindow(media->window);
    SDL_Quit();

    return 0;
}
