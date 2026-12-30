#include <simple_runtime/state.h>
#include <kernel/file_descriptor.h>
#include <kernel/port.h>
#include <errno.h>
#include <fcntl.h>
#include <stdint.h>
#include <unistd.h>
#include <sys/types.h>


#define STDIO_PORT_CHUNK_SIZE 1024


static uint64_t file_from_posix_fd(int fd);
static ssize_t write_file(int fd, const void *buffer, uint64_t size);
static ssize_t write_standard_stream(int fd, const void *buffer, uint64_t size);


int open(const char *path, const int flags, ...)
{
    if (path == NULL) {
        errno = EFAULT;
        return -1;
    }

    const int supported_flags = O_ACCMODE | O_CREAT | O_EXCL | O_TRUNC | O_APPEND | O_CLOEXEC;
    if ((flags & ~supported_flags) != 0) {
        errno = ENOTSUP;
        return -1;
    }

    file_mode mode = {
        .existence = file_must_exist,
        .initial_content = file_content_preserve,
    };
    switch (flags & O_ACCMODE) {
        case O_RDONLY:
            mode.access = file_access_read_only;
            break;
        case O_WRONLY:
            mode.access = file_access_write_only;
            break;
        case O_RDWR:
            mode.access = file_access_read_write;
            break;
        default:
            errno = EINVAL;
            return -1;
    }

    if ((flags & O_EXCL) != 0 && (flags & O_CREAT) == 0) {
        errno = EINVAL;
        return -1;
    }
    if ((flags & O_CREAT) != 0) {
        mode.existence = (flags & O_EXCL) != 0 ? file_must_be_new : file_may_be_created;
    }
    if ((flags & (O_TRUNC | O_APPEND)) != 0 && mode.access == file_access_read_only) {
        errno = EINVAL;
        return -1;
    }
    if ((flags & O_TRUNC) != 0) {
        mode.initial_content = file_content_clear;
    }
    if ((flags & O_APPEND) != 0) {
        mode.handle.append = true;
    }

    const uint64_t fd = state.api->file_open(path, mode);
    if (fd == FD_INVALID) {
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

    const int64_t result = state.api->file_read(file_from_posix_fd(__fd), __nbyte, __buf);
    if (result < 0) {
        errno = EBADF;
        return -1;
    }
    return (ssize_t)result;
}


ssize_t write(const int __fd, const void *__buf, const size_t __nbyte)
{
    if (__fd < 0) {
        errno = EBADF;
        return -1;
    }
    if ((__buf == NULL && __nbyte != 0) || __nbyte > INT64_MAX) {
        errno = EINVAL;
        return -1;
    }
    if (__nbyte == 0) {
        return 0;
    }
    if (__fd == 1 || __fd == 2) {
        return write_standard_stream(__fd, __buf, __nbyte);
    }
    return write_file(__fd, __buf, __nbyte);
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

    const int64_t result = state.api->file_seek(file_from_posix_fd(__fildes), __offset, origin);
    if (result < 0) {
        errno = EINVAL;
        return -1;
    }
    return result;
}


int close(const int __fildes)
{
    if (__fildes == 1 || __fildes == 2) {
        uint64_t *target_pid = __fildes == 1 ? &state.stdout_pid : &state.stderr_pid;
        if (*target_pid == PORT_INVALID) {
            errno = EBADF;
            return -1;
        }
        *target_pid = PORT_INVALID;
        return 0;
    }
    if (__fildes < 0 || !state.api->file_close(file_from_posix_fd(__fildes))) {
        errno = EBADF;
        return -1;
    }
    return 0;
}


// TODO: Implement unlink and rename when a writable filesystem supports them.
int unlink(const char *__path) {
    errno = ENOSYS;
    return -1;
}
int rename(const char *old_path, const char *new_path) {
    errno = ENOSYS;
    return -1;
}


int mkdir(const char *path, mode_t mode) {
    errno = EROFS;
    return -1;
}


static uint64_t file_from_posix_fd(const int fd) {
    return fd == 0 ? FD_STDIN : (uint64_t)fd;
}
static ssize_t write_file(const int fd, const void *buffer, const uint64_t size) {
    while (true) {
        const int64_t result = state.api->file_write(file_from_posix_fd(fd), size, buffer);
        if (result < 0) {
            errno = EBADF;
            return -1;
        }
        if ((uint64_t)result > size) {
            errno = EIO;
            return -1;
        }
        if (result > 0) {
            return (ssize_t)result;
        }
    }
}
static ssize_t write_standard_stream(const int fd, const void *buffer, const uint64_t size) {
    const uint64_t target_pid = fd == 1 ? state.stdout_pid : state.stderr_pid;
    if (target_pid == PORT_INVALID) {
        return (ssize_t)size;
    }

    const uint16_t channel = fd == 1 ? PORT_CHANNEL_STDOUT : PORT_CHANNEL_STDERR;
    const uint64_t chunk = size < STDIO_PORT_CHUNK_SIZE ? size : STDIO_PORT_CHUNK_SIZE;
    while (true) {
        const port_send_result result = state.api->port_send(target_pid, channel, chunk, buffer);
        if (result == port_send_sent) {
            return (ssize_t)chunk;
        }
        if (result == port_send_full) {
            continue;
        }
        if (result == port_send_invalid_argument) {
            errno = EINVAL;
        }
        else if (result == port_send_too_large) {
            errno = EMSGSIZE;
        }
        else {
            errno = EPIPE;
        }
        return -1;
    }
}
