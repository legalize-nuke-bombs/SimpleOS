#pragma once

#include <SDL3/SDL.h>
#include <shared/types.h>


typedef struct video {
    SDL_Window *window;
    SDL_Surface *doom_surface;
} video;


bool video_create(video *this, uint64_t tab);
void video_destroy(video *this);
bool video_create_doom_surface(video *this);
bool video_draw(video *this);
void video_set_title(video *this, const char *title);
