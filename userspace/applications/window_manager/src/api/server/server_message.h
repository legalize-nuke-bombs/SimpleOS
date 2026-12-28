#pragma once

#include "server_message_type.h"
#include "server_message_accepted.h"
#include "server_message_rejected.h"
#include "server_message_frame_done.h"
#include "server_message_key.h"
#include "server_message_visibility.h"
#include "server_message_close.h"


typedef struct {
    server_message_type type;
    union {
        server_message_accepted accepted;
        server_message_rejected rejected;
        server_message_frame_done frame_done;
        server_message_key key;
        server_message_visibility visibility;
        server_message_close close;
    };
} server_message;
