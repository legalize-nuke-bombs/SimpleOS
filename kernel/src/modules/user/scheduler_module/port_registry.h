#pragma once

#include <kernel/port.h>


void port_registry_create();
void port_registry_destroy();
bool port_registry_create_port(uint64_t owner_pid, uint64_t capacity);
void port_registry_destroy_task(uint64_t owner_pid);
bool port_registry_has_port(uint64_t owner_pid);
port_send_result port_registry_send(uint64_t sender_pid, uint64_t target_pid, uint16_t channel, uint64_t size, const void *data);
port_receive_result port_registry_receive(uint64_t receiver_pid, void *buffer, uint64_t capacity, port_message_info *info);
