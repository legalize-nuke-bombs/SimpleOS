#include "video.h"
#include <simple_runtime.h>


static bool SIMPLEOS_WindowIsCurrent(SDL_WindowData *data);


bool SIMPLEOS_CreateWindow(SDL_VideoDevice *_this, SDL_Window *window, const SDL_PropertiesID create_props) {
    SDL_VideoData *video = _this->internal;
    if (video->window != NULL) {
        return SDL_SetError("SimpleOS currently supports one window per process");
    }

    const SDL_WindowFlags requested_flags = (SDL_WindowFlags)SDL_GetNumberProperty(create_props, SDL_PROP_WINDOW_CREATE_FLAGS_NUMBER, 0);
    const SDL_WindowFlags flags = window->flags | requested_flags;
    if (requested_flags & SDL_WINDOW_HIDDEN) {
        return SDL_SetError("SimpleOS does not support initially hidden windows");
    }
    if (flags & (SDL_WINDOW_OPENGL | SDL_WINDOW_VULKAN | SDL_WINDOW_METAL | SDL_WINDOW_TOOLTIP | SDL_WINDOW_POPUP_MENU)) {
        return SDL_SetError("Unsupported SimpleOS window type");
    }

    SDL_WindowData *data = SDL_calloc(1, sizeof(SDL_WindowData));
    if (data == NULL) {
        return false;
    }
    data->tab = state.display_tab;
    if (!state.api->display_book_tab(data->tab)) {
        SDL_free(data);
        return SDL_SetError("Failed to book SimpleOS display tab");
    }

    data->pixels = SDL_calloc(1, state.api->graphics_size());
    if (data->pixels == NULL) {
        state.api->display_release_tab(data->tab);
        SDL_free(data);
        return false;
    }

    video->window = window;
    window->internal = data;
    data->visible = SIMPLEOS_WindowIsCurrent(data);
    return true;
}
void SIMPLEOS_ShowWindow(SDL_VideoDevice *_this, SDL_Window *window) {
    SDL_WindowData *data = window->internal;
    if (data != NULL && data->visible) {
        SDL_SetKeyboardFocus(window);
    }
}

void SIMPLEOS_DestroyWindow(SDL_VideoDevice *_this, SDL_Window *window) {
    SDL_WindowData *data = window->internal;
    if (data == NULL) {
        return;
    }
    state.api->display_release_tab(data->tab);
    SDL_free(data->pixels);
    SDL_free(data);
    window->internal = NULL;
    SDL_VideoData *video = _this->internal;
    video->window = NULL;
}

bool SIMPLEOS_CreateWindowFramebuffer(SDL_VideoDevice *_this, SDL_Window *window, SDL_PixelFormat *format, void **pixels, int *pitch) {
    const SDL_WindowData *data = window->internal;
    const uint64_t pitch_bytes = (uint64_t)state.api->graphics_pitch() * sizeof(uint32_t);
    if (data == NULL || data->pixels == NULL || pitch_bytes > INT32_MAX) {
        return SDL_SetError("Invalid SimpleOS window framebuffer");
    }
    *format = SDL_PIXELFORMAT_XRGB8888;
    *pixels = data->pixels;
    *pitch = (int)pitch_bytes;
    return true;
}
bool SIMPLEOS_UpdateWindowFramebuffer(SDL_VideoDevice *_this, SDL_Window *window, const SDL_Rect *rects, const int numrects) {
    if (numrects < 0) {
        return SDL_InvalidParamError("numrects");
    }
    if (rects == NULL && numrects > 0) {
        return SDL_InvalidParamError("rects");
    }
    if (numrects == 0) {
        return true;
    }

    SDL_WindowData *data = window->internal;
    if (data == NULL) {
        return SDL_SetError("Invalid SimpleOS framebuffer update");
    }
    if (!SIMPLEOS_WindowIsCurrent(data)) {
        return true;
    }
    if (state.api->graphics_put_pixels(data->tab, data->pixels, state.api->graphics_size())) {
        return true;
    }

    // A tab switch may race the present; dropping that frame is not an error.
    if (!SIMPLEOS_WindowIsCurrent(data)) {
        return true;
    }
    return SDL_SetError("Failed to present SimpleOS window framebuffer");
}
void SIMPLEOS_DestroyWindowFramebuffer(SDL_VideoDevice *_this, SDL_Window *window) {

}


static bool SIMPLEOS_WindowIsCurrent(SDL_WindowData *data) {
    bool visible = false;
    uint64_t current_tab = UINT64_MAX;
    state.api->display_get_current_tab(&visible, &current_tab);
    return visible && current_tab == data->tab;
}
