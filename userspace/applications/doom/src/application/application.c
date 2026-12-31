#include "application.h"
#include "../input/input.h"
#include "../../upstream/doomgeneric/doomgeneric.h"
#include "../../upstream/doomgeneric/i_system.h"


static application *active;

extern int show_endoom;


static void application_on_exit();


bool application_create(application *this, const char *program, const char *wad) {
    if (this == nullptr || active != nullptr) {
        return false;
    }
    *this = (application){0};
    if (!video_create(&this->video)) {
        return false;
    }

    active = this;
    this->running = true;
    I_AtExit(application_on_exit, true);
    show_endoom = 0;
    this->doom_argv[0] = (char*)program;
    this->doom_argv[1] = "-iwad";
    this->doom_argv[2] = (char*)wad;
    this->doom_argv[3] = "-nogui";
    this->doom_argv[4] = nullptr;
    doomgeneric_Create(4, this->doom_argv);
    return true;
}
void application_destroy(application *this) {
    if (this == nullptr) {
        return;
    }
    video_destroy(&this->video);
    this->running = false;
    if (active == this) {
        active = nullptr;
    }
}
void application_run(application *this) {
    if (this == nullptr) {
        return;
    }
    while (this->running) {
        doomgeneric_Tick();
    }
}


void DG_Init() {
    if (active == nullptr || !video_create_doom_surface(&active->video)) {
        I_Error("SDL_CreateSurfaceFrom failed: %s", SDL_GetError());
    }
}
void DG_DrawFrame() {
    if (active == nullptr || !video_draw(&active->video)) {
        I_Error("SimpleOS video presentation failed: %s", SDL_GetError());
    }
}
int DG_GetKey(int *pressed, unsigned char *key) {
    bool quit;
    const int result = input_get_key(pressed, key, &quit);
    if (quit && active != nullptr) {
        active->running = false;
    }
    return result;
}
void DG_SetWindowTitle(const char *title) {
    if (active != nullptr) {
        video_set_title(&active->video, title);
    }
}


static void application_on_exit() {
    application_destroy(active);
}
