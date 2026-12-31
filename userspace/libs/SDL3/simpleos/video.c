#include "video.h"
#include <simple_runtime.h>


static bool SIMPLEOS_VideoInit(SDL_VideoDevice *_this) {
    if (!SDL_SetHintWithPriority(SDL_HINT_FRAMEBUFFER_ACCELERATION, "0", SDL_HINT_DEFAULT)) {
        if (SDL_GetHint(SDL_HINT_FRAMEBUFFER_ACCELERATION) == nullptr) {
            return false;
        }
        SDL_ClearError();
    }

    const uint32_t width = state.api->graphics_width();
    const uint32_t height = state.api->graphics_height();
    if (width == 0 || height == 0 || width > INT32_MAX || height > INT32_MAX) {
        return SDL_SetError("Invalid SimpleOS framebuffer dimensions");
    }

    SDL_DisplayMode mode;
    SDL_zero(mode);
    mode.format = SDL_PIXELFORMAT_XRGB8888;
    mode.w = (int)width;
    mode.h = (int)height;
    return SDL_AddBasicVideoDisplay(&mode) != 0;
}
static void SIMPLEOS_VideoQuit(SDL_VideoDevice *_this) {

}


static bool SIMPLEOS_SetDisplayMode(SDL_VideoDevice *_this, SDL_VideoDisplay *display, SDL_DisplayMode *mode) {
    return mode != nullptr && mode->format == SDL_PIXELFORMAT_XRGB8888 && mode->w == (int)state.api->graphics_width() && mode->h == (int)state.api->graphics_height();
}


static void SIMPLEOS_DeleteDevice(SDL_VideoDevice *device);
static SDL_VideoDevice* SIMPLEOS_CreateDevice() {
    SDL_VideoDevice *device = SDL_calloc(1, sizeof(SDL_VideoDevice));
    SDL_VideoData *data = SDL_calloc(1, sizeof(SDL_VideoData));
    if (device == nullptr || data == nullptr) {
        SDL_free(data);
        SDL_free(device);
        return nullptr;
    }

    device->internal = data;
    device->device_caps = VIDEO_DEVICE_CAPS_FULLSCREEN_ONLY;
    device->VideoInit = SIMPLEOS_VideoInit;
    device->VideoQuit = SIMPLEOS_VideoQuit;
    device->SetDisplayMode = SIMPLEOS_SetDisplayMode;
    device->CreateSDLWindow = SIMPLEOS_CreateWindow;
    device->ShowWindow = SIMPLEOS_ShowWindow;
    device->DestroyWindow = SIMPLEOS_DestroyWindow;
    device->CreateWindowFramebuffer = SIMPLEOS_CreateWindowFramebuffer;
    device->UpdateWindowFramebuffer = SIMPLEOS_UpdateWindowFramebuffer;
    device->DestroyWindowFramebuffer = SIMPLEOS_DestroyWindowFramebuffer;
    device->PumpEvents = SIMPLEOS_PumpEvents;
    device->free = SIMPLEOS_DeleteDevice;
    return device;
}
static void SIMPLEOS_DeleteDevice(SDL_VideoDevice *device) {
    if (device != nullptr) {
        SDL_free(device->internal);
        SDL_free(device);
    }
}


VideoBootStrap PRIVATE_bootstrap = {
    .name = "simpleos", .desc = "SDL SimpleOS video driver",
    .create = SIMPLEOS_CreateDevice,
    .ShowMessageBox = nullptr,
    .is_preferred = false
};
