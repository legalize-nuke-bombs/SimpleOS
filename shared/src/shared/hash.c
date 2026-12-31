#include "hash.h"


uint64_t hash_u64(uint64_t value) {
    value ^= value >> 30;
    value *= 0xBF58476D1CE4E5B9ULL;
    value ^= value >> 27;
    value *= 0x94D049BB133111EBULL;
    value ^= value >> 31;
    return value;
}


uint64_t hash_string(const char *value) {
    if (value == nullptr) {
        return 0;
    }
    uint64_t hash = 14695981039346656037ULL;
    for (const char *cursor = value; *cursor != '\0'; cursor++) {
        hash = (hash ^ (uint8_t)*cursor) * 1099511628211ULL;
    }
    return hash;
}
