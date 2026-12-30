#pragma once

#include "SDL_internal.h"
#include "video/SDL_sysvideo.h"


struct SDL_WindowData {
    uint64_t tab;
    uint32_t *pixels;
    bool visible;
};

bool SIMPLEOS_CreateWindow(SDL_VideoDevice *_this, SDL_Window *window, SDL_PropertiesID create_props);
void SIMPLEOS_ShowWindow(SDL_VideoDevice *_this, SDL_Window *window);
void SIMPLEOS_DestroyWindow(SDL_VideoDevice *_this, SDL_Window *window);

bool SIMPLEOS_CreateWindowFramebuffer(SDL_VideoDevice *_this, SDL_Window *window, SDL_PixelFormat *format, void **pixels, int *pitch);
bool SIMPLEOS_UpdateWindowFramebuffer(SDL_VideoDevice *_this, SDL_Window *window, const SDL_Rect *rects, int numrects);
void SIMPLEOS_DestroyWindowFramebuffer(SDL_VideoDevice *_this, SDL_Window *window);
