#include "file_offers.h"
#include <shared/limits.h>


void file_offers_create(file_offers *this) {
    file_offer_list_create(&this->list);
    this->next_id = 1;
}
void file_offers_destroy(file_offers *this) {
    for (uint64_t i = 0; i < file_offer_list_count(&this->list); i++) {
        file_offer offer = *file_offer_list_get(&this->list, i);
        file_offer_destroy(&offer);
    }
    file_offer_list_destroy(&this->list);
    this->next_id = 0;
}


bool file_offers_add(file_offers *this, file_offer *offer) {
    if (this->next_id == 0) {
        return false;
    }

    file_offer stored = *offer;
    stored.id = this->next_id;
    if (!file_offer_list_add(&this->list, stored)) {
        return false;
    }

    offer->id = stored.id;
    this->next_id = this->next_id == UINT64_MAX ? 0 : this->next_id + 1;
    return true;
}
const file_offer* file_offers_find(const file_offers *this, const uint64_t id) {
    for (uint64_t i = 0; i < file_offer_list_count(&this->list); i++) {
        const file_offer *offer = file_offer_list_get(&this->list, i);
        if (offer->id == id) {
            return offer;
        }
    }
    return NULL;
}
bool file_offers_remove(file_offers *this, const uint64_t id) {
    for (uint64_t i = 0; i < file_offer_list_count(&this->list); i++) {
        const file_offer *offer = file_offer_list_get(&this->list, i);
        if (offer->id != id) {
            continue;
        }

        file_offer removed = *offer;
        const uint64_t last = file_offer_list_count(&this->list) - 1;
        if (i != last) {
            file_offer_list_set(&this->list, i, *file_offer_list_get(&this->list, last));
        }
        file_offer_list_pop_back(&this->list);
        file_offer_destroy(&removed);
        return true;
    }
    return false;
}
