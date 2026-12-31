#pragma once

#include <shared/types.h>
#include <kernel/input/input_key.h>
#include <kernel/input/input_visibility.h>


#define WM_PROTOCOL_VERSION 3
#define WM_PIPE_RECORDS 64
#define WM_FILE_COUNT 3
#define WM_COMMANDS_FILE_INDEX 0
#define WM_RESPONSES_FILE_INDEX 1
#define WM_FRAMEBUFFER_FILE_INDEX 2


typedef enum wm_pixel_format {
    wm_pixel_format_xrgb8888
} wm_pixel_format;

typedef struct wm_connect {
    uint64_t framebuffer_size;
    uint32_t width;
    uint32_t height;
    uint32_t pitch;
    uint32_t version;
    wm_pixel_format format;
} wm_connect;

typedef enum wm_client_message_type {
    wm_client_message_connect,
    wm_client_message_frame_ready,
    wm_client_message_close
} wm_client_message_type;

typedef struct wm_client_message {
    wm_client_message_type type;
    union {
        wm_connect connect;
    };
} wm_client_message;

typedef enum wm_server_message_type {
    wm_server_message_accepted,
    wm_server_message_rejected,
    wm_server_message_frame_done,
    wm_server_message_key,
    wm_server_message_visibility,
    wm_server_message_input_reset,
    wm_server_message_close
} wm_server_message_type;

typedef struct wm_server_message {
    wm_server_message_type type;
    union {
        input_key key;
        input_visibility visibility;
    };
} wm_server_message;
