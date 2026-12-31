#pragma once

#include "task_files.h"
#include <kernel/fs/file_offer.h>


void file_offers_create();
void file_offers_destroy();
void file_offers_destroy_task(uint64_t pid);

bool file_offers_add(uint64_t source_pid, uint64_t target_pid, const task_files *source_files, uint64_t count, const uint64_t *fds);
file_share_result file_offers_next(uint64_t target_pid, file_offer_inbox_entry *entry);
bool file_offers_accept(uint64_t target_pid, uint64_t source_pid, uint64_t offer_id, uint64_t count, task_files *target_files, uint64_t *fds);
bool file_offers_reject(uint64_t target_pid, uint64_t source_pid, uint64_t offer_id);
