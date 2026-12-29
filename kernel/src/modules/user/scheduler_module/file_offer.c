#include "file_offer.h"
#include "modules/user/disk_module/disk_module.h"


void file_offer_create(file_offer *this) {
    *this = (file_offer){0};
}
void file_offer_destroy(file_offer *this) {
    for (uint64_t i = 0; i < this->count; i++) {
        disk_module_file_close(this->files[i]);
    }
    file_offer_create(this);
}
