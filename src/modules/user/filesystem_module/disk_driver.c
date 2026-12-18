//
// Created by nikita on 18.12.2026.
//

#include "disk_driver.h"

const struct disk_driver disk_driver_empty = {

};

bool disk_driver_is_empty(const struct disk_driver *this) {
    return this->size == NULL && this->read == NULL;
}
bool disk_driver_is_valid(const struct disk_driver *this) {
    return this->size && this->read;
}
bool disk_driver_equal(const struct disk_driver *this, const struct disk_driver *dd) {
    return this->size == dd->size && this->read == dd->read;
}