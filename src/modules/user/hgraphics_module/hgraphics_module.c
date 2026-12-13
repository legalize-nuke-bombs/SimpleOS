//
// Created by nikita on 13.12.2026.
//

#include "hgraphics_module.h"

#include "../../core/graphics_module/graphics_module.h"
#include "../memory_module/memory_module.h"
#include "../memory_module/mpage.h"


static void hgraphics_module_on_create();
static void hgraphics_module_on_destroy();
const struct user_module_vtable hgraphics_module_vtable = {
    .base.name = "hgraphics",
    .base.on_create = hgraphics_module_on_create,
    .base.on_destroy = hgraphics_module_on_destroy,
    MODULE_DEPS(&memory_module)
};
struct hgraphics_module {
    struct user_module base;
    uint32_t *bb;
    uint64_t bb_paged_size;
} hgraphics_module;


static void hgraphics_module_on_create() {
    const uint64_t bb_size = graphics_module_fb_size();
    hgraphics_module.bb_paged_size = bb_size / MPAGE_SIZE + (bb_size % MPAGE_SIZE > 0);
    hgraphics_module.bb = memory_module_reserve_pages(hgraphics_module.bb_paged_size);
    if (hgraphics_module.bb) {
        graphics_module_setup_bb(hgraphics_module.bb);
    }
}
static void hgraphics_module_on_destroy() {
    if (hgraphics_module.bb) {
        graphics_module_drop_bb(hgraphics_module.bb);
        memory_module_free_pages(hgraphics_module.bb, hgraphics_module.bb_paged_size);
    }
}