#include "video.h"
#include <simple_runtime.h>
#include <kernel/fs/file_error.h>
#include <kernel/fs/file_descriptor.h>


static bool SIMPLEOS_OpenChannel(uint64_t record_size, uint64_t *writer, uint64_t *reader);
static void SIMPLEOS_CloseFiles(SDL_WindowData *data);
static bool SIMPLEOS_WriteMessage(SDL_WindowData *data, const wm_client_message *message);
static bool SIMPLEOS_SendMessage(SDL_WindowData *data, wm_client_message_type type);


bool SIMPLEOS_CreateWindow(SDL_VideoDevice *_this, SDL_Window *window, const SDL_PropertiesID create_props) {
    SDL_VideoData *video = _this->internal;
    const uint32_t width = state.api->graphics_width();
    const uint32_t height = state.api->graphics_height();
    if (video->window != nullptr) {
        return SDL_SetError("SimpleOS currently supports one window per process");
    }
    const SDL_WindowFlags requested_flags = (SDL_WindowFlags)SDL_GetNumberProperty(create_props, SDL_PROP_WINDOW_CREATE_FLAGS_NUMBER, 0);
    if ((requested_flags & SDL_WINDOW_FULLSCREEN) == 0 || (window->pending_flags & SDL_WINDOW_FULLSCREEN) == 0) {
        return SDL_SetError("SimpleOS currently supports fullscreen windows only");
    }
    if ((window->flags & (SDL_WINDOW_OPENGL | SDL_WINDOW_VULKAN | SDL_WINDOW_METAL | SDL_WINDOW_TOOLTIP | SDL_WINDOW_POPUP_MENU)) != 0) {
        return SDL_SetError("Unsupported SimpleOS window type");
    }
    if (window->w != (int)width || window->h != (int)height) {
        return SDL_SetError("SimpleOS window dimensions must match the display");
    }

    SDL_WindowData *data = SDL_calloc(1, sizeof(SDL_WindowData));
    if (data == nullptr) {
        return false;
    }
    *data = (SDL_WindowData){
        .commands_fd = FD_INVALID,
        .responses_fd = FD_INVALID,
        .framebuffer_fd = FD_INVALID,
        .visible = true,
    };
    const char *error = "Failed to create SimpleOS window";
    uint64_t commands_reader = FD_INVALID;
    uint64_t responses_writer = FD_INVALID;
    uint64_t shared_framebuffer = FD_INVALID;
    uint64_t wm_pid = 0;
    for (uint64_t attempt = 0; attempt < 5000 && wm_pid == 0; attempt++) {
        wm_pid = state.api->service_find("wm");
        if (wm_pid == 0) {
            SDL_Delay(1);
        }
    }
    if (wm_pid == 0) {
        error = "SimpleOS window manager service is unavailable";
        goto fail;
    }

    if (!SIMPLEOS_OpenChannel(sizeof(wm_client_message), &data->commands_fd, &commands_reader) ||
        !SIMPLEOS_OpenChannel(sizeof(wm_server_message), &responses_writer, &data->responses_fd)) {
        error = "Failed to create SimpleOS control channels";
        goto fail;
    }
    const int64_t framebuffer = state.api->shm_create(state.api->graphics_size());
    if (framebuffer < 0) {
        error = "Failed to create SimpleOS shared framebuffer";
        goto fail;
    }
    data->framebuffer_fd = (uint64_t)framebuffer;
    data->pixels = state.api->file_direct_write(data->framebuffer_fd);
    if (data->pixels == nullptr) {
        error = "Failed to access SimpleOS shared framebuffer";
        goto fail;
    }
    const int64_t opened_framebuffer = state.api->shm_open(data->framebuffer_fd, file_access_read_only);
    if (opened_framebuffer < 0) {
        error = "Failed to share SimpleOS framebuffer";
        goto fail;
    }
    shared_framebuffer = (uint64_t)opened_framebuffer;

    const uint64_t files[WM_FILE_COUNT] = {
        [WM_COMMANDS_FILE_INDEX] = commands_reader,
        [WM_RESPONSES_FILE_INDEX] = responses_writer,
        [WM_FRAMEBUFFER_FILE_INDEX] = shared_framebuffer,
    };
    if (!state.api->file_share(wm_pid, WM_FILE_COUNT, files)) {
        error = "Failed to offer SimpleOS window files";
        goto fail;
    }
    state.api->file_close(commands_reader);
    state.api->file_close(responses_writer);
    state.api->file_close(shared_framebuffer);
    commands_reader = FD_INVALID;
    responses_writer = FD_INVALID;
    shared_framebuffer = FD_INVALID;

    video->window = window;
    window->internal = data;
    const wm_client_message connect = {
        .type = wm_client_message_connect,
        .connect = {
            .framebuffer_size = state.api->graphics_size(),
            .width = width,
            .height = height,
            .pitch = state.api->graphics_pitch(),
            .version = WM_PROTOCOL_VERSION,
            .format = wm_pixel_format_xrgb8888,
        },
    };
    if (!SIMPLEOS_WriteMessage(data, &connect)) {
        error = "Failed to connect to SimpleOS window manager";
        goto fail;
    }
    while (!data->accepted && !data->rejected && !data->disconnected) {
        SIMPLEOS_PumpEvents(_this);
        SDL_Delay(1);
    }
    if (!data->accepted) {
        error = "SimpleOS window manager rejected the connection";
        goto fail;
    }

    window->x = 0;
    window->y = 0;
    SDL_SetKeyboardFocus(data->visible ? window : nullptr);
    return true;

fail:
    if (commands_reader != FD_INVALID) state.api->file_close(commands_reader);
    if (responses_writer != FD_INVALID) state.api->file_close(responses_writer);
    if (shared_framebuffer != FD_INVALID) state.api->file_close(shared_framebuffer);
    SIMPLEOS_CloseFiles(data);
    SDL_free(data);
    window->internal = nullptr;
    video->window = nullptr;
    return SDL_SetError("%s", error);
}
void SIMPLEOS_ShowWindow(SDL_VideoDevice *_this, SDL_Window *window) {
    const SDL_WindowData *data = window->internal;
    if (data != nullptr && data->visible) {
        SDL_SetKeyboardFocus(window);
    }
}
void SIMPLEOS_DestroyWindow(SDL_VideoDevice *_this, SDL_Window *window) {
    SDL_WindowData *data = window->internal;
    if (data == nullptr) {
        return;
    }
    if (data->accepted && !data->disconnected) {
        SIMPLEOS_SendMessage(data, wm_client_message_close);
    }
    SIMPLEOS_CloseFiles(data);
    SDL_free(data);
    window->internal = nullptr;
    SDL_VideoData *video = _this->internal;
    video->window = nullptr;
}

bool SIMPLEOS_CreateWindowFramebuffer(SDL_VideoDevice *_this, SDL_Window *window, SDL_PixelFormat *format, void **pixels, int *pitch) {
    const SDL_WindowData *data = window->internal;
    const uint64_t pitch_bytes = (uint64_t)state.api->graphics_pitch() * sizeof(uint32_t);
    if (data == nullptr || data->pixels == nullptr || pitch_bytes > INT32_MAX) {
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
    if (rects == nullptr && numrects > 0) {
        return SDL_InvalidParamError("rects");
    }
    if (numrects == 0) {
        return true;
    }

    SDL_WindowData *data = window->internal;
    if (data == nullptr || !data->accepted || data->disconnected || data->frame_pending) {
        return SDL_SetError("Invalid SimpleOS framebuffer update");
    }
    if (!SIMPLEOS_SendMessage(data, wm_client_message_frame_ready)) {
        return SDL_SetError("Failed to present SimpleOS window framebuffer");
    }
    data->frame_pending = true;
    while (data->frame_pending && !data->disconnected) {
        SIMPLEOS_PumpEvents(_this);
        SDL_Delay(1);
    }
    return !data->frame_pending && data->accepted && !data->disconnected ? true : SDL_SetError("SimpleOS window presentation failed");
}
void SIMPLEOS_DestroyWindowFramebuffer(SDL_VideoDevice *_this, SDL_Window *window) {

}


static bool SIMPLEOS_OpenChannel(const uint64_t record_size, uint64_t *writer, uint64_t *reader) {
    const int64_t created = state.api->pipe_create(WM_PIPE_RECORDS * record_size, record_size);
    if (created < 0) {
        return false;
    }
    const int64_t opened = state.api->pipe_open((uint64_t)created, file_access_read_only);
    if (opened < 0) {
        state.api->file_close((uint64_t)created);
        return false;
    }
    *writer = (uint64_t)created;
    *reader = (uint64_t)opened;
    return true;
}
static void SIMPLEOS_CloseFiles(SDL_WindowData *data) {
    if (data->commands_fd != FD_INVALID) state.api->file_close(data->commands_fd);
    if (data->responses_fd != FD_INVALID) state.api->file_close(data->responses_fd);
    if (data->framebuffer_fd != FD_INVALID) state.api->file_close(data->framebuffer_fd);
    data->commands_fd = FD_INVALID;
    data->responses_fd = FD_INVALID;
    data->framebuffer_fd = FD_INVALID;
    data->pixels = nullptr;
}
static bool SIMPLEOS_WriteMessage(SDL_WindowData *data, const wm_client_message *message) {
    while (!data->disconnected) {
        const int64_t written = state.api->file_write(data->commands_fd, sizeof(*message), message);
        if (written == sizeof(*message)) {
            return true;
        }
        if (written != file_error_would_block) {
            return false;
        }
        SDL_Delay(1);
    }
    return false;
}
static bool SIMPLEOS_SendMessage(SDL_WindowData *data, const wm_client_message_type type) {
    const wm_client_message message = {.type = type};
    return SIMPLEOS_WriteMessage(data, &message);
}
