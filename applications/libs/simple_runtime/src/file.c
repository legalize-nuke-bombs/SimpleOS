#include "file.h"
#include "state.h"
#include <errno.h>
#include <fcntl.h>
#include <stdint.h>
#include <unistd.h>


#define FILES_MAX 16
#define FIRST_FD 3

static void *files[FILES_MAX];


static int file_index(const int fd)
{
    if (fd < FIRST_FD || fd >= FIRST_FD + FILES_MAX) {
        return -1;
    }
    return fd - FIRST_FD;
}


int open(const char *path, const int flags, ...)
{
    if (path == NULL) {
        errno = EFAULT;
        return -1;
    }
    if (flags != O_RDONLY) {
        errno = EROFS;
        return -1;
    }
    if (state.api->file_open == NULL) {
        errno = ENOSYS;
        return -1;
    }

    for (uint64_t i = 0; i < FILES_MAX; i++) {
        if (files[i] != NULL) {
            continue;
        }
        void *file = state.api->file_open(path);
        if (file == NULL) {
            errno = ENOENT;
            return -1;
        }
        files[i] = file;
        return (int)i + FIRST_FD;
    }

    errno = EMFILE;
    return -1;
}


ssize_t read(const int __fd, void *__buf, const size_t __nbyte)
{
    const int index = file_index(__fd);
    if (index < 0 || files[index] == NULL) {
        errno = EBADF;
        return -1;
    }
    if ((__buf == NULL && __nbyte != 0) || __nbyte > INT64_MAX) {
        errno = EINVAL;
        return -1;
    }
    if (state.api->file_read == NULL) {
        errno = ENOSYS;
        return -1;
    }
    return (ssize_t)state.api->file_read(files[index], __nbyte, __buf);
}


ssize_t write(const int __fd, const void *__buf, const size_t __nbyte)
{
    const int index = file_index(__fd);
    if (index < 0 || files[index] == NULL) {
        errno = EBADF;
        return -1;
    }
    errno = EBADF;
    return -1;
}


off_t lseek(const int __fildes, const off_t __offset, const int __whence)
{
    const int index = file_index(__fildes);
    if (index < 0 || files[index] == NULL) {
        errno = EBADF;
        return -1;
    }
    if (state.api->file_seek == NULL) {
        errno = ENOSYS;
        return -1;
    }

    file_seek_origin origin;
    switch (__whence) {
        case SEEK_SET:
            origin = file_seek_set;
            break;
        case SEEK_CUR:
            origin = file_seek_current;
            break;
        case SEEK_END:
            origin = file_seek_end;
            break;
        default:
            errno = EINVAL;
            return -1;
    }

    const int64_t result = state.api->file_seek(files[index], __offset, origin);
    if (result < 0) {
        errno = EINVAL;
        return -1;
    }
    return result;
}


int close(const int __fildes)
{
    const int index = file_index(__fildes);
    if (index < 0 || files[index] == NULL) {
        errno = EBADF;
        return -1;
    }
    if (state.api->file_close == NULL) {
        errno = ENOSYS;
        return -1;
    }
    if (!state.api->file_close(files[index])) {
        errno = EIO;
        return -1;
    }
    files[index] = NULL;
    return 0;
}


void files_close_all()
{
    if (state.api->file_close == NULL) {
        return;
    }
    for (uint64_t i = 0; i < FILES_MAX; i++) {
        if (files[i] != NULL) {
            state.api->file_close(files[i]);
            files[i] = NULL;
        }
    }
}
