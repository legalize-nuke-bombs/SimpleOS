#pragma once

#include "../video/video.h"


typedef struct application {
    video video;
    bool running;
    char *doom_argv[5];
} application;


bool application_create(application *this, const char *program, const char *wad, uint64_t tab);
void application_destroy(application *this);
void application_run(application *this);
