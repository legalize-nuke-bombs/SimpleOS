//
// Created by nikita on 06.12.2026.
//

#ifndef SIMPLEOS_MODULE_STATUS_H
#define SIMPLEOS_MODULE_STATUS_H

enum module_status {
    module_status_fresh = 0, // Fresh must be zero because zero is default value for structs
    module_status_created,
    module_status_started,
    module_status_stopped,
    module_status_destroyed
};

#endif //SIMPLEOS_MODULE_STATUS_H
