#include "port_registry.h"
#include <shared/tdict.h>
#include <shared/hash.h>
#include <shared/memory.h>
#include <shared/limits.h>
#include "modules/user/heap_module/heap_module.h"


typedef struct port_record_header {
    uint64_t sender_pid;
    uint64_t size;
    uint16_t channel;
    uint16_t reserved16;
    uint32_t reserved32;
} port_record_header;

_Static_assert(sizeof(port_record_header) == 24, "Invalid port record header size");

typedef struct port_packet_read {
    uint64_t sender_pid;
    uint64_t size;
    uint64_t offset;
    uint16_t channel;
    bool active;
} port_packet_read;

typedef struct task_port {
    uint8_t *buffer;
    uint64_t capacity;
    uint64_t read_offset;
    uint64_t write_offset;
    uint64_t used;
    port_packet_read current;
} task_port;

static uint64_t task_ports_hash_fn(const uint64_t *key);
static bool task_ports_equals_fn(const uint64_t *a, const uint64_t *b);
TDICT_DEFINE(task_ports, uint64_t, task_port, task_ports_hash_fn, task_ports_equals_fn, heap_module_allocate, heap_module_free);


typedef struct port_registry {
    task_ports ports;
} port_registry;
// TODO: Add sender access control and per-sender resource limits.
static port_registry registry;


static task_port* port_registry_get_port(uint64_t owner_pid);
static uint64_t port_offset_advance(const task_port *port, uint64_t offset, uint64_t size);
static void port_buffer_write(task_port *port, uint64_t offset, const void *data, uint64_t size);
static void port_buffer_read(const task_port *port, uint64_t offset, void *data, uint64_t size);


void port_registry_create() {
    task_ports_create(&registry.ports);
}
void port_registry_destroy() {
    task_ports_iterator iterator = task_ports_begin(&registry.ports);
    task_port *port;
    while (task_ports_next(&registry.ports, &iterator, NULL, &port)) {
        heap_module_free(port->buffer);
    }
    task_ports_destroy(&registry.ports);
}


bool port_registry_create_port(const uint64_t owner_pid, const uint64_t capacity) {
    if (owner_pid == 0 || capacity < sizeof(port_record_header) || capacity > UINT64_MAX / 2 || port_registry_has_port(owner_pid)) {
        return false;
    }

    uint8_t *buffer = heap_module_allocate(capacity);
    if (buffer == NULL) {
        return false;
    }
    task_port port = {
        .buffer = buffer,
        .capacity = capacity,
    };
    if (!task_ports_try_add(&registry.ports, &owner_pid, port)) {
        heap_module_free(buffer);
        return false;
    }
    return true;
}
void port_registry_destroy_task(const uint64_t owner_pid) {
    task_port *port = port_registry_get_port(owner_pid);
    if (port == NULL) {
        return;
    }
    heap_module_free(port->buffer);
    port->buffer = NULL;
    task_ports_remove(&registry.ports, &owner_pid);
}
bool port_registry_has_port(const uint64_t owner_pid) {
    return port_registry_get_port(owner_pid) != NULL;
}


port_send_result port_registry_send(const uint64_t sender_pid, const uint64_t target_pid, const uint16_t channel, const uint64_t size, const void *data) {
    if (sender_pid == 0 || target_pid == 0 || channel == PORT_CHANNEL_INVALID || (data == NULL && size)) {
        return port_send_invalid_argument;
    }

    task_port *port = port_registry_get_port(target_pid);
    if (port == NULL) {
        return port_send_target_unavailable;
    }
    if (size > port->capacity - sizeof(port_record_header)) {
        return port_send_too_large;
    }

    const uint64_t record_size = sizeof(port_record_header) + size;
    if (record_size > port->capacity - port->used) {
        return port_send_full;
    }

    const port_record_header header = {
        .sender_pid = sender_pid,
        .size = size,
        .channel = channel,
    };
    port_buffer_write(port, port->write_offset, &header, sizeof(header));
    if (size) {
        const uint64_t payload_offset = port_offset_advance(port, port->write_offset, sizeof(header));
        port_buffer_write(port, payload_offset, data, size);
    }
    port->write_offset = port_offset_advance(port, port->write_offset, record_size);
    port->used += record_size;
    return port_send_sent;
}
port_receive_result port_registry_receive(const uint64_t receiver_pid, void *buffer, const uint64_t capacity, port_message_info *info) {
    if (receiver_pid == 0 || info == NULL || (buffer == NULL && capacity)) {
        return port_receive_invalid_argument;
    }

    task_port *port = port_registry_get_port(receiver_pid);
    if (port == NULL) {
        return port_receive_no_port;
    }
    if (!port->current.active) {
        if (port->used == 0) {
            return port_receive_empty;
        }

        port_record_header header;
        port_buffer_read(port, port->read_offset, &header, sizeof(header));
        port->read_offset = port_offset_advance(port, port->read_offset, sizeof(header));
        port->used -= sizeof(header);
        port->current = (port_packet_read){
            .sender_pid = header.sender_pid,
            .size = header.size,
            .channel = header.channel,
            .active = true,
        };
    }

    const uint64_t remaining = port->current.size - port->current.offset;
    *info = (port_message_info){
        .sender_pid = port->current.sender_pid,
        .size = port->current.size,
        .offset = port->current.offset,
        .channel = port->current.channel,
    };
    if (remaining && capacity == 0) {
        return port_receive_buffer_too_small;
    }

    const uint64_t read_size = remaining < capacity ? remaining : capacity;
    if (read_size) {
        port_buffer_read(port, port->read_offset, buffer, read_size);
        port->read_offset = port_offset_advance(port, port->read_offset, read_size);
        port->used -= read_size;
        port->current.offset += read_size;
    }
    info->read_size = read_size;
    if (port->current.offset == port->current.size) {
        info->flags = PORT_MESSAGE_FLAG_END;
        port->current.active = false;
    }
    return port_receive_received;
}


static task_port* port_registry_get_port(const uint64_t owner_pid) {
    return task_ports_get_ptr(&registry.ports, &owner_pid);
}
static uint64_t port_offset_advance(const task_port *port, const uint64_t offset, const uint64_t size) {
    uint64_t advanced = offset + size;
    if (advanced >= port->capacity) {
        advanced -= port->capacity;
    }
    return advanced;
}
static void port_buffer_write(task_port *port, uint64_t offset, const void *data, const uint64_t size) {
    if (size == 0) {
        return;
    }
    const uint64_t until_end = port->capacity - offset;
    const uint64_t first = size < until_end ? size : until_end;
    memcpy(port->buffer + offset, data, first);
    if (size > first) {
        memcpy(port->buffer, (const uint8_t*)data + first, size - first);
    }
}
static void port_buffer_read(const task_port *port, uint64_t offset, void *data, const uint64_t size) {
    if (size == 0) {
        return;
    }
    const uint64_t until_end = port->capacity - offset;
    const uint64_t first = size < until_end ? size : until_end;
    memcpy(data, port->buffer + offset, first);
    if (size > first) {
        memcpy((uint8_t*)data + first, port->buffer, size - first);
    }
}


static uint64_t task_ports_hash_fn(const uint64_t *key) {
    return hash_u64(*key);
}
static bool task_ports_equals_fn(const uint64_t *a, const uint64_t *b) {
    return *a == *b;
}
