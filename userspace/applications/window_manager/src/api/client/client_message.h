#pragma once

#include "client_message_type.h"
#include "client_message_connect.h"
#include "client_message_frame_ready.h"
#include "client_message_close.h"


typedef struct {
    client_message_type type;
    union {
        client_message_connect connect;
        client_message_frame_ready frame_ready;
        client_message_close close;
    };
} client_message;
