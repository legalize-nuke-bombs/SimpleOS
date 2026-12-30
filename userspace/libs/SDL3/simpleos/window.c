#include "video.h"
#include <simple_runtime.h>


bool SIMPLEOS_CreateWindow(SDL_VideoDevice *_this, SDL_Window *window, const SDL_PropertiesID create_props) {
    SDL_VideoData *video = _this->internal;
    const uint32_t width = state.api->graphics_width();
    const uint32_t height = state.api->graphics_height();
    if (video->window != NULL) {
        return SDL_SetError("SimpleOS currently supports one window per process");
    }
    const SDL_WindowFlags requested_flags = (SDL_WindowFlags)SDL_GetNumberProperty(create_props, SDL_PROP_WINDOW_CREATE_FLAGS_NUMBER, 0);
    if ((requested_flags & SDL_WINDOW_FULLSCREEN) == 0 || (window->pending_flags & SDL_WINDOW_FULLSCREEN) == 0) {
        return SDL_SetError("SimpleOS currently supports fullscreen windows only");
    }
    if ((window->flags & (SDL_WINDOW_OPENGL | SDL_WINDOW_VULKAN | SDL_WINDOW_TOOLTIP | SDL_WINDOW_POPUP_MENU)) != 0) {
        return SDL_SetError("Unsupported SimpleOS window type");
    }
    if (window->w != (int)width || window->h != (int)height) {
        return SDL_SetError("SimpleOS window dimensions must match the display");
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
    window->x = 0;
    window->y = 0;
    state.api->display_get_current_tab(&data->visible, NULL);
    SDL_SetKeyboardFocus(data->visible ? window : NULL);
    return true;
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
    const SDL_WindowData *data = window->internal;
    if (data == NULL || (rects == NULL && numrects != 0)) {
        return SDL_SetError("Invalid SimpleOS framebuffer update");
    }
    if (numrects && data->visible && !state.api->graphics_put_pixels(data->tab, data->pixels, state.api->graphics_size())) {
        return SDL_SetError("Failed to present SimpleOS window framebuffer");
    }
    return true;
}
void SIMPLEOS_DestroyWindowFramebuffer(SDL_VideoDevice *_this, SDL_Window *window) {

}
