#pragma once

#include <simple_runtime.h>
#include <window_manager.h>


typedef struct {
    uint64_t pid;
    uint64_t commands_fd;
    uint64_t responses_fd;
    uint64_t framebuffer_fd;
    const uint32_t *pixels;
    bool connected;
} client;

typedef enum {
    client_event_none,
    client_event_frame,
    client_event_disconnected,
    client_event_error
} client_event;

void client_create(client *this);
void client_destroy(client *this);
bool client_alive(const client *this);
bool client_take_files(client *this, const event_reliable_files_shared *files);
void client_reject_files(const event_reliable_files_shared *files);
client_event client_next(client *this);
bool client_frame_done(const client *this);
bool client_send_key(const client *this, event_unreliable_key key);
bool client_send_visibility(const client *this, bool visible);
bool client_send_input_reset(const client *this, bool visible);
bool client_send_close(const client *this);
