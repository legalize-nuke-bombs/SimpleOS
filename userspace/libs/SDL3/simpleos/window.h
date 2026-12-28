#pragma once

#include "SDL_internal.h"
#include "video/SDL_sysvideo.h"
#include <simple_runtime.h>
#include <window_manager.h>


struct SDL_WindowData {
    uint64_t wm_pid;
    uint64_t commands_fd;
    uint64_t responses_fd;
    uint64_t framebuffer_fd;
    uint32_t *pixels;
    bool accepted;
    bool rejected;
    bool frame_pending;
    bool close_sent;
    bool visible;
};

bool SIMPLEOS_CreateWindow(SDL_VideoDevice *_this, SDL_Window *window, SDL_PropertiesID create_props);
void SIMPLEOS_DestroyWindow(SDL_VideoDevice *_this, SDL_Window *window);
bool SIMPLEOS_CreateWindowFramebuffer(SDL_VideoDevice *_this, SDL_Window *window, SDL_PixelFormat *format, void **pixels, int *pitch);
bool SIMPLEOS_UpdateWindowFramebuffer(SDL_VideoDevice *_this, SDL_Window *window, const SDL_Rect *rects, int numrects);
void SIMPLEOS_DestroyWindowFramebuffer(SDL_VideoDevice *_this, SDL_Window *window);
bool SIMPLEOS_SendMessage(const SDL_WindowData *data, client_message_type type);
bool SIMPLEOS_ServerAlive(const SDL_WindowData *data);
