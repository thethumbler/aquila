/** \file
 * The operations on open files: each goes to the open file's `fops`, which
 * its opener chose: its filesystem's, its device's (the device layer's
 * `fops.open` for a device node, `vfs_devnode()`),
 * a pipe's or a socket's. What is left here is what every kind shares:
 * checks that are about the file's mode, and what a missing operation
 * answers.
 *
 * A missing operation fails with `-ENOSYS`, except `lseek` (`-ESPIPE`: it
 * is a stream) and `trunc` (`-EINVAL`: it has no length to change).
 */

#include <core/system.h>
#include <fs/vfs.h>
#include <fs/posix.h>
#include <fs/pipe.h>
#include <aquila/fcntl.h>

/**
 * Opens a file whose vnode is set, and chooses what operates on it: its
 * device's driver, a FIFO's pipe, or its filesystem.
 *
 * @param file  the file, its vnode and flags set
 * @return 0, `-EISDIR` to write to a directory, `-ENOSYS`, or the open's
 *         error
 */
int vfs_file_open(struct file *file)
{
    if (!file || !file->vnode || !file->vnode->fs)
        return -EINVAL;

    /* directories are only read (with readdir) */
    if (S_ISDIR(file->vnode->mode) && (file->flags & (O_WRONLY | O_RDWR)))
        return -EISDIR;

    /* a device node: the device layer opens it (and gives the file its
     * driver's `fops`) */
    if (ISDEV(file->vnode)) {
        const struct fs *devnode = vfs_devnode();

        if (!devnode || !devnode->fops.open)
            return -ENODEV;

        return devnode->fops.open(file);
    }

    /* a FIFO's open file becomes an end of its pipe (and has its fops) */
    if (S_ISFIFO(file->vnode->mode))
        return pipefs_fifo_open(file);

    file->fops = &file->vnode->fs->fops;

    if (!file->fops->open)
        return -ENOSYS;

    return file->fops->open(file);
}

/**
 * Reads from an open file, at its offset.
 *
 * @param file  the open file
 * @param io    where the data goes, and how much is wanted
 * @return the number of bytes read, 0 at the end, `-EISDIR` for a
 *         directory, or a negative errno
 */
ssize_t vfs_file_read(struct file *file, struct iobuf *io)
{
    if (!file || !file->fops)
        return -EINVAL;

    /* directories are read with readdir */
    if (file->vnode && S_ISDIR(file->vnode->mode))
        return -EISDIR;

    if (!file->fops->read)
        return -ENOSYS;

    return file->fops->read(file, io);
}

/**
 * Writes to an open file, at its offset.
 *
 * @param file  the open file
 * @param io    the data, and how much of it
 * @return the number of bytes written, or a negative errno
 */
ssize_t vfs_file_write(struct file *file, struct iobuf *io)
{
    if (!file || !file->fops)
        return -EINVAL;

    if (!file->fops->write)
        return -ENOSYS;

    return file->fops->write(file, io);
}

/**
 * Passes an `ioctl()` request to an open file's device, filesystem or
 * socket.
 *
 * @param file     the open file
 * @param request  the request
 * @param argp     its argument
 * @return the request's result, or a negative errno
 */
int vfs_file_ioctl(struct file *file, int request, void *argp)
{
    if (!file || !file->fops)
        return -EINVAL;

    if (!file->fops->ioctl)
        return -ENOSYS;

    return file->fops->ioctl(file, request, argp);
}

/**
 * Moves an open file's offset.
 *
 * @param file    the open file
 * @param offset  the offset, or the distance to move it
 * @param whence  `SEEK_SET`, `SEEK_CUR` or `SEEK_END`
 * @return the new offset, `-ESPIPE` for a pipe, or a negative errno
 */
off_t vfs_file_lseek(struct file *file, off_t offset, int whence)
{
    if (!file || !file->fops)
        return -EINVAL;

    /* pipes, terminals and sockets can't seek */
    if (!file->fops->lseek)
        return -ESPIPE;

    return file->fops->lseek(file, offset, whence);
}

/**
 * Reads the next entry of an open directory.
 *
 * @param file    the open directory
 * @param dirent  the entry, filled in
 * @return 1 if an entry was read, 0 at the end, `-ENOTDIR`, or a negative
 *         errno
 */
ssize_t vfs_file_readdir(struct file *file, struct dirent *dirent)
{
    if (!file || !file->fops || !file->vnode)
        return -EINVAL;

    if (!S_ISDIR(file->vnode->mode))
        return -ENOTDIR;

    if (!file->fops->readdir)
        return -ENOSYS;

    return file->fops->readdir(file, dirent);
}

/**
 * Closes an open file, when its last reference goes: its lock is
 * released, then its socket, device or filesystem closes it.
 *
 * @param file  the open file
 * @return 0, or a negative errno
 */
ssize_t vfs_file_close(struct file *file)
{
    if (!file || !file->fops)
        return -EINVAL;

    vfs_file_lock_release(file);

    if (file->fops->close)
        return file->fops->close(file);

    /* by default, the vnode's reference is dropped */
    return file->vnode ? posix_file_close(file) : 0;
}

/**
 * Changes the length of an open file.
 *
 * @param file  the open file
 * @param len   the new length, in bytes
 * @return 0, `-EINVAL` for a socket or a device, or a negative errno
 */
int vfs_file_trunc(struct file *file, off_t len)
{
    if (!file || !file->fops || !file->fops->trunc)
        return -EINVAL;

    return file->fops->trunc(file, len);
}

/**
 * Finds the wait queue that a reader (or a writer) of an open file sleeps
 * on until it can go on, which `poll()` and `select()` wait on too. A
 * socket says which; a device's and a pipe's are their vnode's (see
 * `fs/posix/read.c` and `write.c`).
 *
 * @param file   the open file
 * @param write  whether it's the writers' queue, rather than the readers'
 * @return the wait queue, or NULL if there's none to tell
 */
struct waitq *vfs_file_wait_queue(struct file *file, int write)
{
    if (file->fops && file->fops->wait_queue)
        return file->fops->wait_queue(file, write);

    if (!file->vnode)
        return NULL;

    return write ? file->vnode->write_queue : file->vnode->read_queue;
}

/**
 * Says whether a read of an open file would go on without waiting, for
 * `poll()` and `select()`. A regular file or a directory never waits.
 *
 * @param file  the open file
 * @param size  how many bytes would be read
 * @return 1 if it would, 0 if it would wait, or a negative errno
 */
int vfs_file_can_read(struct file *file, size_t size)
{
    if (!file || !file->fops)
        return -EINVAL;

    /* reading a regular file or a directory never waits */
    if (file->vnode && (S_ISREG(file->vnode->mode) || S_ISDIR(file->vnode->mode)))
        return 1;

    if (!file->fops->can_read)
        return -ENOSYS;

    return file->fops->can_read(file, size);
}

/**
 * Says whether a write to an open file would go on without waiting, for
 * `poll()`, `select()` and non-blocking writes. A regular file never
 * waits.
 *
 * @param file  the open file
 * @param size  how many bytes would be written
 * @return 1 if it would, 0 if it would wait, or a negative errno
 */
int vfs_file_can_write(struct file *file, size_t size)
{
    if (!file || !file->fops)
        return -EINVAL;

    if (file->vnode && S_ISREG(file->vnode->mode))
        return 1;

    if (!file->fops->can_write)
        return -ENOSYS;

    return file->fops->can_write(file, size);
}

/**
 * Says whether an open file is at its end, so that a read returns 0
 * rather than waiting.
 *
 * @param file  the open file
 * @return 1 at the end, 0 otherwise, or a negative errno
 */
int vfs_file_eof(struct file *file)
{
    if (!file || !file->fops)
        return -EINVAL;

    if (!file->fops->eof)
        return -ENOSYS;

    return file->fops->eof(file);
}
