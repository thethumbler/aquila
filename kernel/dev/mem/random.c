/** \file
 * `/dev/random` and `/dev/urandom` (character devices 1, 8 and 1, 9),
 * which are the same: the kernel's generator (core/random.c) read and
 * stirred from user space.
 */

#include <core/system.h>
#include <core/string.h>
#include <core/random.h>
#include <dev/dev.h>
#include <fs/posix.h>

#include <memdev.h>

/** Reads random bytes, a buffer at a time; the buffer is wiped after. */
static ssize_t randomdev_read(struct devid *dd __unused, off_t offset __unused, struct iobuf *io)
{
    uint8_t buf[256];
    size_t size = io->resid, done = 0;

    while (done < size) {
        size_t len = MIN(size - done, sizeof(buf));
        random_get(buf, len);

        ssize_t r = iobuf_out(io, buf, len);

        if (r < 0) {
            memset(buf, 0, sizeof(buf));
            return done ? (ssize_t) done : r;
        }

        done += r;

        if ((size_t) r < len)
            break;
    }

    memset(buf, 0, sizeof(buf));
    return done;
}

/** Stirs what is written into the pool. */
static ssize_t randomdev_write(struct devid *dd __unused, off_t offset __unused, struct iobuf *io)
{
    uint8_t buf[256];
    size_t size = io->resid, done = 0;

    while (done < size) {
        ssize_t len = iobuf_in(io, buf, MIN(size - done, sizeof(buf)));

        if (len <= 0)
            return done ? (ssize_t) done : len;

        for (ssize_t i = 0; i < len; ++i)
            random_add((uint32_t) buf[i] << (8 * ((done + i) % 4)));

        done += len;
    }

    return done;
}

struct dev randomdev = {
    .read  = randomdev_read,
    .write = randomdev_write,

    .fops  = {
        .open  = posix_file_open,
        .read  = posix_file_read,
        .write = posix_file_write,
        .close = posix_file_close,

        .can_read  = __vfs_can_always,
        .can_write = __vfs_can_always,
        .eof       = __vfs_eof_never,
    },
};
