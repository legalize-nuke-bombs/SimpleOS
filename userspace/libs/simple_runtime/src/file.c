#include "state.h"
#include <errno.h>
#include <fcntl.h>
#include <stdint.h>
#include <unistd.h>


int open(const char *path, const int flags, ...)
{
    if (path == NULL) {
        errno = EFAULT;
        return -1;
    }

    file_mode mode;
    switch (flags & O_ACCMODE) {
        case O_RDONLY:
            mode = FILE_MODE_READ;
            break;
        case O_WRONLY:
            mode = FILE_MODE_WRITE;
            break;
        case O_RDWR:
            mode = FILE_MODE_READ | FILE_MODE_WRITE;
            break;
        default:
            errno = EINVAL;
            return -1;
    }

    const uint64_t fd = state.api->file_open(path, mode);
    if (fd == 0) {
        errno = ENOENT;
        return -1;
    }
    if (fd > INT32_MAX) {
        state.api->file_close(fd);
        errno = EMFILE;
        return -1;
    }
    return (int)fd;
}


ssize_t read(const int __fd, void *__buf, const size_t __nbyte)
{
    if (__fd < 0) {
        errno = EBADF;
        return -1;
    }
    if ((__buf == NULL && __nbyte != 0) || __nbyte > INT64_MAX) {
        errno = EINVAL;
        return -1;
    }

    const int64_t result = state.api->file_read((uint64_t)__fd, __nbyte, __buf);
    if (result < 0) {
        errno = EBADF;
        return -1;
    }
    return (ssize_t)result;
}


ssize_t write(const int __fd, const void *__buf, const size_t __nbyte)
{
    if (__fd != 1) {
        errno = EBADF;
        return -1;
    }
    if ((__buf == NULL && __nbyte != 0) || __nbyte > INT64_MAX) {
        errno = EINVAL;
        return -1;
    }

    while (!state.api->stdout_write(__nbyte, __buf)) {}
    return (ssize_t)__nbyte;
}


off_t lseek(const int __fildes, const off_t __offset, const int __whence)
{
    if (__fildes < 0) {
        errno = EBADF;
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

    const int64_t result = state.api->file_seek((uint64_t)__fildes, __offset, origin);
    if (result < 0) {
        errno = EINVAL;
        return -1;
    }
    return result;
}


int close(const int __fildes)
{
    if (__fildes < 0 || !state.api->file_close((uint64_t)__fildes)) {
        errno = EBADF;
        return -1;
    }
    return 0;
}
