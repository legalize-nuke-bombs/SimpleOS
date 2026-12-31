#include "client.h"
#include <kernel/fs/file_error.h>
#include <kernel/fs/file_descriptor.h>


static bool client_send(const client *this, wm_server_message_type type);
static bool client_write(const client *this, const wm_server_message *message);
static bool client_handle_connect(client *this, const wm_connect *connect);


void client_create(client *this) {
    *this = (client){
        .commands_fd = FD_INVALID,
        .responses_fd = FD_INVALID,
        .framebuffer_fd = FD_INVALID,
    };
}
void client_destroy(client *this) {
    if (this->commands_fd != FD_INVALID) state.api->file_close(this->commands_fd);
    if (this->responses_fd != FD_INVALID) state.api->file_close(this->responses_fd);
    if (this->framebuffer_fd != FD_INVALID) state.api->file_close(this->framebuffer_fd);
    client_create(this);
}

bool client_take_files(client *this, const file_offer_inbox_entry *files) {
    if (this->pid || files == nullptr || files->source_pid == 0 || files->count != WM_FILE_COUNT) {
        return false;
    }

    uint64_t fds[WM_FILE_COUNT];
    if (!state.api->file_share_accept(files->source_pid, files->offer_id, WM_FILE_COUNT, fds)) {
        return false;
    }
    this->pid = files->source_pid;
    this->commands_fd = fds[WM_COMMANDS_FILE_INDEX];
    this->responses_fd = fds[WM_RESPONSES_FILE_INDEX];
    this->framebuffer_fd = fds[WM_FRAMEBUFFER_FILE_INDEX];
    return true;
}
void client_reject_files(const file_offer_inbox_entry *files) {
    if (files == nullptr || files->source_pid == 0) {
        return;
    }
    if (files->count == WM_FILE_COUNT) {
        uint64_t fds[WM_FILE_COUNT];
        if (state.api->file_share_accept(files->source_pid, files->offer_id, WM_FILE_COUNT, fds)) {
            client rejected = {
                .commands_fd = FD_INVALID,
                .responses_fd = fds[WM_RESPONSES_FILE_INDEX],
                .framebuffer_fd = FD_INVALID,
            };
            client_send(&rejected, wm_server_message_rejected);
            for (uint64_t i = 0; i < WM_FILE_COUNT; i++) {
                state.api->file_close(fds[i]);
            }
            return;
        }
    }
    state.api->file_share_reject(files->source_pid, files->offer_id);
}

client_event client_next(client *this) {
    wm_client_message message;
    const int64_t size = state.api->file_read(this->commands_fd, sizeof(message), &message);
    if (size == file_error_would_block) {
        return client_event_none;
    }
    if (size == 0) {
        return client_event_disconnected;
    }
    if (size != sizeof(message)) {
        return client_event_error;
    }

    switch (message.type) {
        case wm_client_message_connect:
            return this->connected ? client_event_error : (client_handle_connect(this, &message.connect) ? client_event_none : client_event_error);
        case wm_client_message_frame_ready:
            return this->connected ? client_event_frame : client_event_error;
        case wm_client_message_close:
            return client_event_disconnected;
        default:
            return client_event_error;
    }
}
bool client_frame_done(const client *this) {
    return this->connected && client_send(this, wm_server_message_frame_done);
}
bool client_send_key(const client *this, const input_key key) {
    const wm_server_message message = {
        .type = wm_server_message_key,
        .key = key,
    };
    return this->connected && client_write(this, &message);
}
bool client_send_visibility(const client *this, const bool visible) {
    const wm_server_message message = {
        .type = wm_server_message_visibility,
        .visibility = {.visible = visible},
    };
    return this->connected && client_write(this, &message);
}
bool client_send_input_reset(const client *this, const bool visible) {
    const wm_server_message message = {
        .type = wm_server_message_input_reset,
        .visibility = {.visible = visible},
    };
    return this->connected && client_write(this, &message);
}
bool client_send_close(const client *this) {
    return this->connected && client_send(this, wm_server_message_close);
}


static bool client_send(const client *this, const wm_server_message_type type) {
    const wm_server_message message = {.type = type};
    return client_write(this, &message);
}
static bool client_write(const client *this, const wm_server_message *message) {
    return this->responses_fd != FD_INVALID && state.api->file_write(this->responses_fd, sizeof(*message), message) == sizeof(*message);
}
static bool client_handle_connect(client *this, const wm_connect *connect) {
    const uint64_t framebuffer_size = state.api->graphics_size();
    const bool valid = connect->version == WM_PROTOCOL_VERSION &&
        connect->width == state.api->graphics_width() &&
        connect->height == state.api->graphics_height() &&
        connect->pitch == state.api->graphics_pitch() &&
        connect->format == wm_pixel_format_xrgb8888 &&
        connect->framebuffer_size == framebuffer_size &&
        state.api->file_size(this->framebuffer_fd) == (int64_t)framebuffer_size;
    if (!valid) {
        client_send(this, wm_server_message_rejected);
        return false;
    }

    this->pixels = state.api->file_direct_read(this->framebuffer_fd);
    if (this->pixels == nullptr) {
        client_send(this, wm_server_message_rejected);
        return false;
    }
    this->connected = true;
    bool visible;
    state.api->display_get_current_tab(&visible, nullptr);
    return client_send(this, wm_server_message_accepted) && client_send_visibility(this, visible);
}
