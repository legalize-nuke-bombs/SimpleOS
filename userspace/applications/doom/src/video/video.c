#include "video.h"
#include <simple_runtime.h>
#include "../../upstream/doomgeneric/doomgeneric.h"


bool video_create(video *this) {
    *this = (video){0};
    if (!SDL_Init(SDL_INIT_VIDEO)) {
        return false;
    }

    this->window = SDL_CreateWindow("DOOM", (int)state.api->graphics_width(), (int)state.api->graphics_height(), SDL_WINDOW_FULLSCREEN);
    if (this->window == nullptr) {
        return false;
    }
    return true;
}
void video_destroy(video *this) {
    if (this == nullptr) {
        return;
    }
    if (this->doom_surface != nullptr) {
        SDL_DestroySurface(this->doom_surface);
    }
    if (this->window != nullptr) {
        SDL_DestroyWindow(this->window);
    }
    *this = (video){0};
    SDL_Quit();
}
bool video_create_doom_surface(video *this) {
    if (this == nullptr || this->doom_surface != nullptr) {
        return false;
    }
    this->doom_surface = SDL_CreateSurfaceFrom(
        DOOMGENERIC_RESX,
        DOOMGENERIC_RESY,
        SDL_PIXELFORMAT_XRGB8888,
        DG_ScreenBuffer,
        DOOMGENERIC_RESX * sizeof(uint32_t)
    );
    return this->doom_surface != nullptr;
}
bool video_draw(video *this) {
    if (this == nullptr || this->window == nullptr || this->doom_surface == nullptr) {
        return false;
    }
    if (SDL_GetWindowFlags(this->window) & SDL_WINDOW_OCCLUDED) {
        return true;
    }

    SDL_Surface *window_surface = SDL_GetWindowSurface(this->window);
    return window_surface != nullptr &&
        SDL_BlitSurfaceScaled(this->doom_surface, nullptr, window_surface, nullptr, SDL_SCALEMODE_NEAREST) &&
        SDL_UpdateWindowSurface(this->window);
}
void video_set_title(video *this, const char *title) {
    if (this != nullptr && this->window != nullptr && title != nullptr) {
        SDL_SetWindowTitle(this->window, title);
    }
}
