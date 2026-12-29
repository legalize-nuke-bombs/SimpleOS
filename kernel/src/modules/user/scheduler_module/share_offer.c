#include "share_offer.h"
#include "modules/user/disk_module/disk_module.h"


void share_offer_create(share_offer *this) {
    *this = (share_offer){0};
}
void share_offer_destroy(share_offer *this) {
    for (uint64_t i = 0; i < this->count; i++) {
        disk_module_file_close(this->handles[i]);
    }
    share_offer_create(this);
}


void share_offers_destroy_all(share_offers *this) {
    for (uint64_t i = 0; i < share_offers_count(this); i++) {
        share_offer_destroy(&this->data[i]);
    }
    share_offers_destroy(this);
}
share_offer* share_offers_find(share_offers *this, const uint64_t id) {
    for (uint64_t i = 0; i < share_offers_count(this); i++) {
        share_offer *offer = &this->data[i];
        if (offer->id == id) {
            return offer;
        }
    }
    return NULL;
}
bool share_offers_remove(share_offers *this, const uint64_t id) {
    for (uint64_t i = 0; i < share_offers_count(this); i++) {
        if (this->data[i].id != id) {
            continue;
        }
        share_offer_destroy(&this->data[i]);
        const uint64_t last = share_offers_count(this) - 1;
        if (i != last) {
            this->data[i] = this->data[last];
        }
        share_offers_pop_back(this);
        return true;
    }
    return false;
}
