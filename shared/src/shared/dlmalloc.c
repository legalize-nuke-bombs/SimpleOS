#include "dlmalloc.h"
#include "dlmalloc/backend.h"
#include <shared/memory.h>


#define ONLY_MSPACES 1
#define USE_LOCKS 0
#define HAVE_MORECORE 0
#define HAVE_MMAP 1
#define HAVE_MREMAP 0
#define MMAP_CLEARS 1
#define NO_MALLOC_STATS 1
#define LACKS_SYS_TYPES_H
#define LACKS_SYS_PARAM_H
#define LACKS_SYS_MMAN_H
#define LACKS_FCNTL_H
#define LACKS_UNISTD_H
#define LACKS_ERRNO_H
#define LACKS_STDLIB_H
#define LACKS_STRING_H
#define LACKS_STRINGS_H
#define LACKS_SCHED_H
#define LACKS_TIME_H
#define MALLOC_FAILURE_ACTION
#define ABORT dlmalloc_backend_abort()
#define malloc_getpagesize ((size_t)4096U)

/* Every upstream call site passes an lvalue. The backend replaces the
   requested size with the actual extent size for dlmalloc's bookkeeping. */
#define MMAP(s) dlmalloc_backend_mmap(&(s))
#define DIRECT_MMAP(s) dlmalloc_backend_mmap(&(s))
#define MUNMAP(a, s) dlmalloc_backend_munmap((a), (s))

#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wgnu-null-pointer-arithmetic"
#pragma clang diagnostic ignored "-Wunused-but-set-variable"
#include "dlmalloc/malloc.c"
#pragma clang diagnostic pop
