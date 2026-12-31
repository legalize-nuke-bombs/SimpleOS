#include "report.h"
#include <inttypes.h>
#include <stdio.h>
#include "snapshot.h"


#define MEMORY_TEXT_CAPACITY 24
#define TABS_TEXT_CAPACITY 256


static void report_print_table(const process_snapshot *snapshot);
static void report_print_detail(const task_representation *task);
static void report_print_memory_detail(const char *label, uint64_t bytes);
static const char *report_state_name(enum task_state state);
static void report_format_memory(uint64_t bytes, char *output);
static void report_format_tabs(const bool *booked_tabs, char *output);


void report_print_list(void) {
    process_snapshot snapshot;
    if (!snapshot_acquire(&snapshot)) {
        return;
    }
    report_print_table(&snapshot);
    snapshot_destroy(&snapshot);
}


void report_print_process(const uint64_t pid) {
    process_snapshot snapshot;
    if (!snapshot_acquire(&snapshot)) {
        return;
    }

    const task_representation *task = nullptr;
    for (uint64_t i = 0; i < snapshot.copied_tasks; i++) {
        if (snapshot.tasks[i].pid == pid) {
            task = &snapshot.tasks[i];
            break;
        }
    }
    if (task == nullptr) {
        printf("process_manager: PID %" PRIu64 " is not present; it may have exited\n", pid);
    }
    else {
        report_print_detail(task);
    }
    snapshot_destroy(&snapshot);
}


void report_print_help(void) {
    puts("list - print a fresh PID-sorted process table");
    puts("show <pid> - print every field for one process");
    puts("help - show this help");
    puts("quit - exit the process manager");
}


static void report_print_table(const process_snapshot *const snapshot) {
    printf("%-5s %-5s %-11s %-22s %-9s %-9s %-9s %-5s %-8s %s\n",
           "PID", "PPID", "STATE", "NAME", "USER MEM", "IMAGE", "STACK",
           "FILES", "TABS", "SERVICE");

    for (uint64_t i = 0; i < snapshot->copied_tasks; i++) {
        const task_representation *const task = &snapshot->tasks[i];
        char memory_used[MEMORY_TEXT_CAPACITY];
        char image_size[MEMORY_TEXT_CAPACITY];
        char stack_size[MEMORY_TEXT_CAPACITY];
        char tabs[TABS_TEXT_CAPACITY];
        report_format_memory(task->memory_used, memory_used);
        report_format_memory(task->image_size, image_size);
        report_format_memory(task->stack_size, stack_size);
        report_format_tabs(task->booked_tabs, tabs);

        const char *const name = task->name[0] == '\0' ? "-" : task->name;
        const char *const service = task->service_name[0] == '\0' ? "-" : task->service_name;
        printf("%-5" PRIu64 " %-5" PRIu64 " %-11s %-22s %-9s %-9s %-9s %-5" PRIu64 " %-8s %s\n",
               task->pid, task->parent_pid, report_state_name(task->state), name,
               memory_used, image_size, stack_size, task->files_count, tabs, service);
    }
    printf("Processes: %" PRIu64 "\n", snapshot->copied_tasks);
}


static void report_print_detail(const task_representation *const task) {
    char tabs[TABS_TEXT_CAPACITY];
    report_format_tabs(task->booked_tabs, tabs);
    const char *const name = task->name[0] == '\0' ? "-" : task->name;
    const char *const service = task->service_name[0] == '\0' ? "-" : task->service_name;

    printf("PID: %" PRIu64 "\n", task->pid);
    printf("PPID: %" PRIu64 "\n", task->parent_pid);
    printf("Name: %s\n", name);
    printf("State: %s\n", report_state_name(task->state));
    if (task->trusted_name == nullptr) {
        puts("Trusted name: untrusted");
    }
    else {
        printf("Trusted name: %s\n", task->trusted_name);
    }
    printf("Files count: %" PRIu64 "\n", task->files_count);
    report_print_memory_detail("User memory", task->memory_used);
    report_print_memory_detail("Image size", task->image_size);
    report_print_memory_detail("Stack size", task->stack_size);
    printf("Service: %s\n", service);
    printf("Booked tabs: %s\n", tabs);
}


static void report_print_memory_detail(const char *const label, const uint64_t bytes) {
    char memory[MEMORY_TEXT_CAPACITY];
    report_format_memory(bytes, memory);
    printf("%s: %s (%" PRIu64 " bytes)\n", label, memory, bytes);
}


static const char *report_state_name(const enum task_state state) {
    switch (state) {
        case task_state_created:
            return "created";
        case task_state_interrupted:
            return "interrupted";
        case task_state_running:
            return "running";
        case task_state_sleeping:
            return "sleeping";
        case task_state_finished:
            return "finished";
        default:
            return "unknown";
    }
}


static void report_format_memory(const uint64_t bytes, char *const output) {
    static const char *const units[] = {"B", "KiB", "MiB", "GiB", "TiB", "PiB", "EiB"};
    uint64_t unit = 0;
    uint64_t divisor = 1;
    uint64_t value = bytes;
    while (value >= 1024 && unit < 6) {
        value /= 1024;
        divisor *= 1024;
        unit++;
    }

    if (unit == 0) {
        snprintf(output, MEMORY_TEXT_CAPACITY, "%" PRIu64 " B", bytes);
    }
    else {
        snprintf(output, MEMORY_TEXT_CAPACITY, "%.1f %s", (double)bytes / (double)divisor, units[unit]);
    }
}


static void report_format_tabs(const bool *const booked_tabs, char *const output) {
    uint64_t offset = 0;
    bool first = true;
    for (uint64_t tab = 0; tab < DISPLAY_MODULE_TABS_NUM; tab++) {
        if (!booked_tabs[tab]) {
            continue;
        }

        const int result = snprintf(output + offset, TABS_TEXT_CAPACITY - offset,
                                    "%s%" PRIu64, first ? "" : ",", tab);
        if (result < 0) {
            snprintf(output, TABS_TEXT_CAPACITY, "unavailable");
            return;
        }
        const uint64_t written = (uint64_t)result;
        if (written >= TABS_TEXT_CAPACITY - offset) {
            output[TABS_TEXT_CAPACITY - 1] = '\0';
            return;
        }
        offset += written;
        first = false;
    }
    if (first) {
        snprintf(output, TABS_TEXT_CAPACITY, "none");
    }
}
