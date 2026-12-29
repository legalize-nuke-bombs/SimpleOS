#pragma once

typedef enum {
    server_message_type_accepted,
    server_message_type_rejected,
    server_message_type_frame_done,
    server_message_type_key,
    server_message_type_visibility,
    server_message_type_input_reset,
    server_message_type_close
} server_message_type;
