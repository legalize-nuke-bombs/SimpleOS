#include <kernel/file_mode.h>


bool file_mode_valid(const file_mode mode) {
    switch (mode.access) {
        case file_access_read_only:
        case file_access_write_only:
        case file_access_read_write:
            break;
        default:
            return false;
    }
    switch (mode.existence) {
        case file_must_exist:
        case file_may_be_created:
        case file_must_be_new:
            break;
        default:
            return false;
    }
    switch (mode.initial_content) {
        case file_content_preserve:
        case file_content_clear:
            break;
        default:
            return false;
    }

    if (mode.access == file_access_read_only && (mode.initial_content == file_content_clear || mode.handle.append)) {
        return false;
    }
    if (!mode.handle.has_max_size && (mode.handle.max_size != 0 || mode.handle.rewrite_on_overflow || mode.handle.clear_on_overflow)) {
        return false;
    }
    if (mode.handle.rewrite_on_overflow && mode.handle.clear_on_overflow) {
        return false;
    }
    if (!mode.handle.has_record_size && mode.handle.record_size != 0) {
        return false;
    }
    if (mode.handle.has_record_size && mode.handle.record_size == 0) {
        return false;
    }
    return !mode.handle.has_record_size || !mode.handle.has_max_size ||
           (mode.handle.max_size >= mode.handle.record_size && mode.handle.max_size % mode.handle.record_size == 0);
}
