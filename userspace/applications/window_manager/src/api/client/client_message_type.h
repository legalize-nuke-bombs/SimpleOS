#pragma once

typedef enum {
    client_message_type_connect,
    client_message_type_frame_ready,
    client_message_type_close
} client_message_type;
