#pragma once

#include <shared/types.h>


#define PORT_INVALID 0
#define PORT_CHANNEL_INVALID 0
#define PORT_CHANNEL_STDIN 1
#define PORT_CHANNEL_STDOUT 2
#define PORT_CHANNEL_STDERR 3
#define PORT_CHANNEL_INPUT 4

#define PORT_MESSAGE_FLAG_END 1

typedef enum port_send_result {
    port_send_sent,
    port_send_invalid_argument,
    port_send_target_unavailable,
    port_send_full,
    port_send_too_large,
} port_send_result;

typedef enum port_receive_result {
    port_receive_received,
    port_receive_empty,
    port_receive_no_port,
    port_receive_buffer_too_small,
    port_receive_invalid_argument,
} port_receive_result;

typedef struct port_message_info {
    uint64_t sender_pid;
    uint64_t size;
    uint64_t offset;
    uint64_t read_size;
    uint16_t channel;
    uint16_t flags;
    uint32_t reserved;
} port_message_info;

_Static_assert(sizeof(port_message_info) == 40, "Invalid port message info size");
