//
// Created by nikita on 16.12.2026.
//

#include "api_module.h"
#include "core/version.h"
#include "modules/core/logger_module/logger_module.h"
#include "modules/core/panic_module/panic_module.h"


static void api_module_on_create();
static void api_module_on_destroy();
const struct core_module_vtable api_module_vtable = {
    .base.name = "api",
    .base.on_create = api_module_on_create,
    .base.on_destroy = api_module_on_destroy
};
struct api_module {
    struct core_module base;
    api api;
} api_module;





static void api_module_set_functions();


static void api_module_on_create() {
    api_module_set_functions();
}
static void api_module_on_destroy() {

}


api* api_module_get_api() {
    return &api_module.api;
}



static API void api_module_api_undefined_function() {
    PANIC(api_module_vtable.base.name, "Function not defined");
}
static API const char* api_module_api_os_name() {
    return "SimpleOS";
}
static API const char* api_module_api_os_version() {
    return VERSION_STR;
}


static void api_module_set_functions() {
    void **table = (void**)&api_module.api;
    void *handler = (void *)api_module_api_undefined_function;
    for (uint64_t i = 0; i < sizeof(api_module.api) / sizeof(void*); i++) {
        table[i] = handler;
    }

    api* api = &api_module.api;
    api->os_name = api_module_api_os_name;
    api->os_version = api_module_api_os_version;
}