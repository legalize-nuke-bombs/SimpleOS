#include "file_offers.h"
#include <shared/tdict.h>
#include <shared/hash.h>


#define FILE_OFFER_MAX_PENDING 64


typedef struct file_offer {
    uint64_t id;
    uint64_t source_pid;
    uint64_t target_pid;
    uint64_t count;
    uint64_t source_fds[FILE_SHARE_MAX_FILES];
    file *files[FILE_SHARE_MAX_FILES];
    bool delivered;
} file_offer;


static uint64_t file_offers_hash_fn(const uint64_t *key) {
    return hash_u64(*key);
}
static bool file_offers_equals_fn(const uint64_t *a, const uint64_t *b) {
    return *a == *b;
}
TDICT_DEFINE(file_offer_dict, uint64_t, file_offer, file_offers_hash_fn, file_offers_equals_fn, heap_module_allocate, heap_module_free);


typedef struct file_offer_registry {
    file_offer_dict offers;
    uint64_t next_id;
} file_offer_registry;
static file_offer_registry registry;


static void file_offer_destroy_files(file_offer *offer);
static bool file_offers_remove_one_for_task(uint64_t pid);


void file_offers_create() {
    file_offer_dict_create(&registry.offers);
    registry.next_id = 1;
}
void file_offers_destroy() {
    file_offer_dict_iterator iterator = file_offer_dict_begin(&registry.offers);
    file_offer *offer;
    while (file_offer_dict_next(&registry.offers, &iterator, nullptr, &offer)) {
        file_offer_destroy_files(offer);
    }
    file_offer_dict_destroy(&registry.offers);
    registry.next_id = 0;
}
void file_offers_destroy_task(const uint64_t pid) {
    while (file_offers_remove_one_for_task(pid)) {
    }
}


bool file_offers_add(const uint64_t source_pid, const uint64_t target_pid, const task_files *source_files, const uint64_t count, const uint64_t *fds) {
    if (source_pid == 0 || target_pid == 0 || source_files == nullptr || fds == nullptr || count == 0 || count > FILE_SHARE_MAX_FILES || registry.next_id == 0 || file_offer_dict_count(&registry.offers) >= FILE_OFFER_MAX_PENDING) {
        return false;
    }

    file_offer offer = {
        .id = registry.next_id,
        .source_pid = source_pid,
        .target_pid = target_pid,
        .count = count,
    };
    for (uint64_t i = 0; i < count; i++) {
        file *source = task_files_get_file(source_files, fds[i]);
        if (source == nullptr || source->vtable->clone == nullptr) {
            file_offer_destroy_files(&offer);
            return false;
        }
        offer.files[i] = file_clone(source);
        if (offer.files[i] == nullptr) {
            file_offer_destroy_files(&offer);
            return false;
        }
        offer.source_fds[i] = fds[i];
    }
    if (!file_offer_dict_try_add(&registry.offers, &offer.id, offer)) {
        file_offer_destroy_files(&offer);
        return false;
    }
    registry.next_id++;
    return true;
}
file_share_result file_offers_next(const uint64_t target_pid, file_offer_inbox_entry *entry) {
    if (target_pid == 0 || entry == nullptr) {
        return file_share_invalid_argument;
    }

    file_offer *selected = nullptr;
    file_offer_dict_iterator iterator = file_offer_dict_begin(&registry.offers);
    file_offer *offer;
    while (file_offer_dict_next(&registry.offers, &iterator, nullptr, &offer)) {
        if (offer->target_pid == target_pid && !offer->delivered && (selected == nullptr || offer->id < selected->id)) {
            selected = offer;
        }
    }
    if (selected == nullptr) {
        return file_share_empty;
    }

    selected->delivered = true;
    *entry = (file_offer_inbox_entry){
        .source_pid = selected->source_pid,
        .offer_id = selected->id,
        .count = selected->count,
    };
    for (uint64_t i = 0; i < selected->count; i++) {
        entry->source_fds[i] = selected->source_fds[i];
    }
    return file_share_received;
}
bool file_offers_accept(const uint64_t target_pid, const uint64_t source_pid, const uint64_t offer_id, const uint64_t count, task_files *target_files, uint64_t *fds) {
    if (target_pid == 0 || source_pid == 0 || offer_id == 0 || target_files == nullptr || fds == nullptr) {
        return false;
    }
    file_offer *offer = file_offer_dict_get_ptr(&registry.offers, &offer_id);
    if (offer == nullptr || offer->source_pid != source_pid || offer->target_pid != target_pid || !offer->delivered || offer->count != count) {
        return false;
    }
    if (!task_files_install_group(target_files, count, offer->files, fds)) {
        return false;
    }
    for (uint64_t i = 0; i < count; i++) {
        offer->files[i] = nullptr;
    }
    return file_offer_dict_remove(&registry.offers, &offer_id);
}
bool file_offers_reject(const uint64_t target_pid, const uint64_t source_pid, const uint64_t offer_id) {
    if (target_pid == 0 || source_pid == 0 || offer_id == 0) {
        return false;
    }
    file_offer *stored = file_offer_dict_get_ptr(&registry.offers, &offer_id);
    if (stored == nullptr || stored->source_pid != source_pid || stored->target_pid != target_pid) {
        return false;
    }

    file_offer offer = *stored;
    if (!file_offer_dict_remove(&registry.offers, &offer_id)) {
        return false;
    }
    file_offer_destroy_files(&offer);
    return true;
}


static void file_offer_destroy_files(file_offer *offer) {
    for (uint64_t i = 0; i < offer->count; i++) {
        if (offer->files[i]) {
            file_close(offer->files[i]);
            offer->files[i] = nullptr;
        }
    }
}
static bool file_offers_remove_one_for_task(const uint64_t pid) {
    file_offer_dict_iterator iterator = file_offer_dict_begin(&registry.offers);
    file_offer *offer;
    while (file_offer_dict_next(&registry.offers, &iterator, nullptr, &offer)) {
        if (offer->source_pid != pid && offer->target_pid != pid) {
            continue;
        }
        file_offer removed = *offer;
        const uint64_t id = offer->id;
        if (!file_offer_dict_remove(&registry.offers, &id)) {
            return false;
        }
        file_offer_destroy_files(&removed);
        return true;
    }
    return false;
}
