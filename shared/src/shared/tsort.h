#ifndef SIMPLEOS_SHARED_TSORT_H
#define SIMPLEOS_SHARED_TSORT_H

#include "types.h"
#include "memory.h"

enum tsort_status {
    tsort_status_ok,
    tsort_status_self_dependency,
    tsort_status_unknown_dependency,
    tsort_status_cycle,
};

#define TSORT_DEFINE(NAME, TYPE, DEPS_COUNT_FN, DEPENDENCY_FN, EQUALS_FN) \
    static inline bool NAME##_contains(TYPE *const *nodes, const uint32_t nodes_count, TYPE const *node) { \
        for (uint32_t i = 0; i < nodes_count; i++) { \
            if (EQUALS_FN(nodes[i], node)) { \
                return true; \
            } \
        } \
        return false; \
    } \
    \
    static inline enum tsort_status NAME##_sort(TYPE **nodes, const uint32_t nodes_count) { \
        if (nodes_count == 0) { \
            return tsort_status_ok; \
        } \
        \
        uint32_t in_degree[nodes_count]; \
        uint32_t queue[nodes_count]; \
        TYPE *sorted[nodes_count]; \
        uint32_t head = 0; \
        uint32_t tail = 0; \
        uint32_t sorted_count = 0; \
        \
        for (uint32_t i = 0; i < nodes_count; i++) { \
            in_degree[i] = DEPS_COUNT_FN(nodes[i]); \
            for (uint32_t d = 0; d < in_degree[i]; d++) { \
                TYPE *const dependency = DEPENDENCY_FN(nodes[i], d); \
                if (EQUALS_FN(nodes[i], dependency)) { \
                    return tsort_status_self_dependency; \
                } \
                if (!NAME##_contains(nodes, nodes_count, dependency)) { \
                    return tsort_status_unknown_dependency; \
                } \
            } \
            if (in_degree[i] == 0) { \
                queue[tail++] = i; \
            } \
        } \
        \
        while (head < tail) { \
            const uint32_t current = queue[head++]; \
            sorted[sorted_count++] = nodes[current]; \
            for (uint32_t i = 0; i < nodes_count; i++) { \
                if (in_degree[i] == 0) { \
                    continue; \
                } \
                const uint32_t deps_count = DEPS_COUNT_FN(nodes[i]); \
                for (uint32_t d = 0; d < deps_count; d++) { \
                    if (EQUALS_FN(DEPENDENCY_FN(nodes[i], d), nodes[current]) && --in_degree[i] == 0) { \
                        queue[tail++] = i; \
                    } \
                } \
            } \
        } \
        \
        if (sorted_count != nodes_count) { \
            return tsort_status_cycle; \
        } \
        memcpy(nodes, sorted, sizeof(TYPE*) * nodes_count); \
        return tsort_status_ok; \
    }

#endif
