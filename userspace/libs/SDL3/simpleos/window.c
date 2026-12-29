#include "video.h"
#include <simple_runtime.h>



static uint64_t SIMPLEOS_OpenPipe(uint64_t record_size);
static void SIMPLEOS_CloseFiles(SDL_WindowData *data);
static bool SIMPLEOS_WriteMessage(const SDL_WindowData *data, const client_message *message);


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
    data->visible = true;
    video->window = window;
    window->internal = data;
    const char *error = "Failed to create SimpleOS window";

    data->wm_pid = state.api->service_find("wm");
    if (data->wm_pid == 0) {
        error = "SimpleOS window manager service is unavailable";
        goto fail;
    }
    data->commands_fd = SIMPLEOS_OpenPipe(sizeof(client_message));
    data->responses_fd = SIMPLEOS_OpenPipe(sizeof(server_message));
    const file_mode framebuffer_mode = {
        .access = file_access_read_write,
        .existence = file_must_be_new,
        .initial_content = file_content_clear,
        .handle = {
            .has_max_size = true,
            .max_size = state.api->graphics_size(),
        },
    };
    data->framebuffer_fd = state.api->file_open("C:/tmp", framebuffer_mode);
    if (data->commands_fd == FD_INVALID || data->responses_fd == FD_INVALID || data->framebuffer_fd == FD_INVALID) {
        error = "Failed to create SimpleOS window IPC files";
        goto fail;
    }

    data->pixels = state.api->file_direct_write(data->framebuffer_fd);
    if (data->pixels == NULL) {
        error = "Failed to access SimpleOS window framebuffer";
        goto fail;
    }
    const uint64_t files[PROTOCOL_FILE_COUNT] = {
        [PROTOCOL_COMMANDS_FILE_INDEX] = data->commands_fd,
        [PROTOCOL_RESPONSES_FILE_INDEX] = data->responses_fd,
        [PROTOCOL_FRAMEBUFFER_FILE_INDEX] = data->framebuffer_fd,
    };
    if (!state.api->file_share(data->wm_pid, PROTOCOL_FILE_COUNT, files)) {
        error = "Failed to share SimpleOS window files";
        goto fail;
    }

    const client_message connect = {
        .type = client_message_type_connect,
        .connect = {
            .framebuffer_size = state.api->graphics_size(),
            .width = width,
            .height = height,
            .pitch = state.api->graphics_pitch(),
            .version = PROTOCOL_VERSION,
            .format = pixel_format_xrgb8888,
        },
    };
    if (!SIMPLEOS_WriteMessage(data, &connect)) {
        error = "Failed to connect to SimpleOS window manager";
        goto fail;
    }
    while (!data->accepted && !data->rejected && SIMPLEOS_ServerAlive(data)) {
        SIMPLEOS_PumpEvents(_this);
    }
    if (!data->accepted) {
        error = "SimpleOS window manager rejected the connection";
        goto fail;
    }

    window->x = 0;
    window->y = 0;
    SDL_SetKeyboardFocus(data->visible ? window : NULL);
    return true;

fail:
    SIMPLEOS_CloseFiles(data);
    SDL_free(data);
    window->internal = NULL;
    video->window = NULL;
    return SDL_SetError("%s", error);
}

void SIMPLEOS_DestroyWindow(SDL_VideoDevice *_this, SDL_Window *window) {
    SDL_WindowData *data = window->internal;
    if (data == NULL) {
        return;
    }
    if (data->accepted && SIMPLEOS_ServerAlive(data)) {
        SIMPLEOS_SendMessage(data, client_message_type_close);
    }
    SIMPLEOS_CloseFiles(data);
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
    SDL_WindowData *data = window->internal;
    if (data == NULL || !data->accepted || data->frame_pending || (rects == NULL && numrects != 0)) {
        return SDL_SetError("Invalid SimpleOS framebuffer update");
    }
    if (numrects == 0) {
        return true;
    }
    if (!SIMPLEOS_SendMessage(data, client_message_type_frame_ready)) {
        return SDL_SetError("Failed to present SimpleOS window framebuffer");
    }
    data->frame_pending = true;
    while (data->frame_pending && data->accepted && SIMPLEOS_ServerAlive(data)) {
        SIMPLEOS_PumpEvents(_this);
    }
    return data->frame_pending || !data->accepted ? SDL_SetError("SimpleOS window presentation failed") : true;
}
void SIMPLEOS_DestroyWindowFramebuffer(SDL_VideoDevice *_this, SDL_Window *window) {

}





static uint64_t SIMPLEOS_OpenPipe(const uint64_t record_size) {
    const file_mode mode = {
        .access = file_access_read_write,
        .existence = file_must_be_new,
        .initial_content = file_content_preserve,
        .handle = {
            .has_max_size = true,
            .max_size = PROTOCOL_PIPE_RECORDS * record_size,
            .has_record_size = true,
            .record_size = record_size,
        },
    };
    return state.api->file_open("B:/tmp", mode);
}
static void SIMPLEOS_CloseFiles(SDL_WindowData *data) {
    if (data->commands_fd != FD_INVALID) {
        state.api->file_close(data->commands_fd);
    }
    if (data->responses_fd != FD_INVALID) {
        state.api->file_close(data->responses_fd);
    }
    if (data->framebuffer_fd != FD_INVALID) {
        state.api->file_close(data->framebuffer_fd);
    }
    data->commands_fd = FD_INVALID;
    data->responses_fd = FD_INVALID;
    data->framebuffer_fd = FD_INVALID;
    data->pixels = NULL;
}




bool SIMPLEOS_ServerAlive(const SDL_WindowData *data) {
    task_representation representation;
    return data != NULL && state.api->task_get_representation(data->wm_pid, &representation) && !task_state_is_finished(representation.state);
}
static bool SIMPLEOS_WriteMessage(const SDL_WindowData *data, const client_message *message) {
    while (true) {
        const int64_t size = state.api->file_write(data->commands_fd, sizeof(*message), message);
        if (size == sizeof(*message)) {
            return true;
        }
        if (size != 0 || !SIMPLEOS_ServerAlive(data)) {
            return false;
        }
    }
}
bool SIMPLEOS_SendMessage(const SDL_WindowData *data, const client_message_type type) {
    const client_message message = {.type = type};
    return SIMPLEOS_WriteMessage(data, &message);
}