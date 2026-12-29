#include "client.h"


static bool client_write(const client *this, const server_message *message) {
    while (true) {
        const int64_t size = state.api->file_write(this->responses_fd, sizeof(*message), message);
        if (size == sizeof(*message)) {
            return true;
        }
        if (size != 0 || !client_alive(this)) {
            return false;
        }
    }
}
static bool client_send(const client *this, const server_message_type type) {
    const server_message message = {.type = type};
    return client_write(this, &message);
}

void client_create(client *this) {
    *this = (client){0};
}
void client_destroy(client *this) {
    if (this->commands_fd != FD_INVALID) {
        state.api->file_close(this->commands_fd);
    }
    if (this->responses_fd != FD_INVALID) {
        state.api->file_close(this->responses_fd);
    }
    if (this->framebuffer_fd != FD_INVALID) {
        state.api->file_close(this->framebuffer_fd);
    }
    client_create(this);
}
bool client_alive(const client *this) {
    task_representation representation;
    return this->pid && state.api->task_get_representation(this->pid, &representation) && !task_state_is_finished(representation.state);
}

bool client_take_files(client *this, const event_reliable_files_shared *files) {
    if (this->pid || files == NULL || files->source_pid == 0 || files->count != PROTOCOL_FILE_COUNT) {
        return false;
    }

    uint64_t fds[PROTOCOL_FILE_COUNT];
    if (!state.api->file_share_accept(files->source_pid, files->offer_id, PROTOCOL_FILE_COUNT, fds)) {
        return false;
    }
    this->pid = files->source_pid;
    this->commands_fd = fds[PROTOCOL_COMMANDS_FILE_INDEX];
    this->responses_fd = fds[PROTOCOL_RESPONSES_FILE_INDEX];
    this->framebuffer_fd = fds[PROTOCOL_FRAMEBUFFER_FILE_INDEX];
    return true;
}
void client_reject_files(const event_reliable_files_shared *files) {
    if (files == NULL || files->source_pid == 0 || files->offer_id == 0) {
        return;
    }
    if (files->count == PROTOCOL_FILE_COUNT) {
        uint64_t fds[PROTOCOL_FILE_COUNT];
        if (state.api->file_share_accept(files->source_pid, files->offer_id, PROTOCOL_FILE_COUNT, fds)) {
            client rejected = {
                .pid = files->source_pid,
                .responses_fd = fds[PROTOCOL_RESPONSES_FILE_INDEX],
            };
            client_send(&rejected, server_message_type_rejected);
            for (uint64_t i = 0; i < PROTOCOL_FILE_COUNT; i++) {
                state.api->file_close(fds[i]);
            }
            return;
        }
    }
    state.api->file_share_reject(files->source_pid, files->offer_id);
}

static bool client_handle_connect(client *this, const client_message_connect *connect) {
    const uint64_t framebuffer_size = state.api->graphics_size();
    const bool valid = !this->connected && connect->version == PROTOCOL_VERSION && connect->width == state.api->graphics_width() && connect->height == state.api->graphics_height() && connect->pitch == state.api->graphics_pitch() && connect->format == pixel_format_xrgb8888 && connect->framebuffer_size == framebuffer_size && state.api->file_size(this->framebuffer_fd) == framebuffer_size;
    this->pixels = valid ? state.api->file_direct_read(this->framebuffer_fd) : NULL;
    if (this->pixels == NULL) {
        client_send(this, server_message_type_rejected);
        return false;
    }

    this->connected = true;
    bool visible;
    state.api->display_get_current_tab(&visible, NULL);
    return client_send(this, server_message_type_accepted) && client_send_visibility(this, visible);
}

client_event client_next(client *this) {
    client_message message;
    const int64_t size = state.api->file_read(this->commands_fd, sizeof(message), &message);
    if (size == 0) {
        return client_event_none;
    }
    if (size != sizeof(message)) {
        return client_event_error;
    }

    switch (message.type) {
        case client_message_type_connect:
            return client_handle_connect(this, &message.connect) ? client_event_none : client_event_error;
        case client_message_type_frame_ready:
            return this->connected ? client_event_frame : client_event_error;
        case client_message_type_close:
            return client_event_disconnected;
        default:
            return client_event_error;
    }
}

bool client_frame_done(const client *this) {
    return this->connected && client_send(this, server_message_type_frame_done);
}
bool client_send_key(const client *this, const event_unreliable_key key) {
    const server_message message = {
        .type = server_message_type_key,
        .key = {.key = key},
    };
    return this->connected && client_write(this, &message);
}
bool client_send_visibility(const client *this, const bool visible) {
    const server_message message = {
        .type = server_message_type_visibility,
        .visibility = {.visible = visible},
    };
    return this->connected && client_write(this, &message);
}
bool client_send_input_reset(const client *this, const bool visible) {
    const server_message message = {
        .type = server_message_type_input_reset,
        .visibility = {.visible = visible},
    };
    return this->connected && client_write(this, &message);
}
bool client_send_close(const client *this) {
    return client_send(this, server_message_type_close);
}
