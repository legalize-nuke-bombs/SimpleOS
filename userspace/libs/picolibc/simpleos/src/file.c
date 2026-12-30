#include <simple_runtime/state.h>
#include <kernel/fs/file_descriptor.h>
#include <kernel/fs/file_error.h>
#include <errno.h>
#include <fcntl.h>
#include <stdint.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/stat.h>


static int file_errno(int64_t result);
static ssize_t write_file(int fd, const void *buffer, uint64_t size);


int open(const char *path, const int flags, ...)
{
    if (path == NULL) {
        errno = EFAULT;
        return -1;
    }

    const int supported_flags = O_ACCMODE | O_CREAT | O_EXCL | O_TRUNC | O_APPEND | O_CLOEXEC;
    if (flags & ~supported_flags) {
        errno = EINVAL;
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
            errno = ENOTSUP;
            return -1;
        default:
            errno = EINVAL;
            return -1;
    }

    if ((flags & O_EXCL) && !(flags & O_CREAT)) {
        errno = EINVAL;
        return -1;
    }
    if (flags & O_CREAT) {
        mode.existence = (flags & O_EXCL) ? file_must_be_new : file_may_be_created;
    }
    if ((flags & (O_TRUNC | O_APPEND)) && mode.access == file_access_read_only) {
        errno = EINVAL;
        return -1;
    }
    if (flags & O_TRUNC) {
        mode.initial_content = file_content_clear;
    }
    if (flags & O_APPEND) {
        mode.append = true;
    }

    const int64_t fd = state.api->file_open(path, mode);
    if (fd < 0) {
        errno = file_errno(fd);
        return -1;
    }
    if (fd > INT32_MAX) {
        state.api->file_close((uint64_t)fd);
        errno = EMFILE;
        return -1;
    }
    return (int)fd;
}


ssize_t read(const int fd, void *buffer, const size_t size)
{
    if (fd < 0) {
        errno = EBADF;
        return -1;
    }
    if ((buffer == NULL && size) || size > INT64_MAX) {
        errno = EFAULT;
        return -1;
    }

    const int64_t result = state.api->file_read((uint64_t)fd, size, buffer);
    if (result < 0) {
        errno = file_errno(result);
        return -1;
    }
    return (ssize_t)result;
}


ssize_t write(const int fd, const void *buffer, const size_t size)
{
    if (fd < 0) {
        errno = EBADF;
        return -1;
    }
    if ((buffer == NULL && size) || size > INT64_MAX) {
        errno = EFAULT;
        return -1;
    }
    if (fd == FD_STDOUT || fd == FD_STDERR) {
        errno = ENOSYS;
        return -1;
    }
    return write_file(fd, buffer, size);
}


off_t lseek(const int fd, const off_t offset, const int whence)
{
    if (fd < 0) {
        errno = EBADF;
        return -1;
    }

    file_seek_origin origin;
    switch (whence) {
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

    const int64_t result = state.api->file_seek((uint64_t)fd, offset, origin);
    if (result < 0) {
        errno = file_errno(result);
        return -1;
    }
    return result;
}


int pipe(int fds[2])
{
    if (fds == NULL) {
        errno = EFAULT;
        return -1;
    }

    int64_t write_fd = state.api->pipe_create(64 * 1024, 0);
    if (write_fd < 0) {
        errno = file_errno(write_fd);
        return -1;
    }
    const int64_t read_fd = state.api->pipe_open((uint64_t)write_fd, file_access_read_only);
    if (read_fd < 0) {
        errno = file_errno(read_fd);
        state.api->file_close((uint64_t)write_fd);
        return -1;
    }
    if (read_fd > INT32_MAX || write_fd > INT32_MAX) {
        state.api->file_close((uint64_t)read_fd);
        state.api->file_close((uint64_t)write_fd);
        errno = EMFILE;
        return -1;
    }

    fds[0] = (int)read_fd;
    fds[1] = (int)write_fd;
    return 0;
}


int close(const int fd)
{
    if (fd < 0 || !state.api->file_close((uint64_t)fd)) {
        errno = EBADF;
        return -1;
    }
    return 0;
}


// TODO: Implement unlink and rename when a writable filesystem supports them.
int unlink(const char *path) {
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


static int file_errno(const int64_t result) {
    switch ((file_error)result) {
        case file_error_invalid_argument:
            return EINVAL;
        case file_error_not_found:
            return ENOENT;
        case file_error_already_exists:
            return EEXIST;
        case file_error_read_only:
            return EROFS;
        case file_error_memory:
            return ENOMEM;
        case file_error_no_resources:
            return EMFILE;
        case file_error_unsupported:
            return ENOSYS;
        case file_error_bad_descriptor:
            return EBADF;
        case file_error_would_block:
            return EAGAIN;
        case file_error_broken_pipe:
            return EPIPE;
        default:
            return EIO;
    }
}
static ssize_t write_file(const int fd, const void *buffer, const uint64_t size) {
    const int64_t result = state.api->file_write((uint64_t)fd, size, buffer);
    if (result < 0) {
        errno = file_errno(result);
        return -1;
    }
    if ((uint64_t)result > size) {
        errno = EIO;
        return -1;
    }
    if (result == 0 && size) {
        errno = EAGAIN;
        return -1;
    }
    return (ssize_t)result;
}
