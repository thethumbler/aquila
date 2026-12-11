#ifndef _DEV_RAMDEV_H
#define _DEV_RAMDEV_H

#include <core/system.h>

/* The RAM disk (dev/rd/ramdisk.c): the boot loader's module, as a block
 * device. */

/** A RAM disk's memory. */
struct ramdev_priv {
    void *addr;
};

#include <dev/dev.h>

extern struct dev rddev;

/* The RAM disk's number and size, if the boot loader loaded one. */
int rd_device(dev_t *dev, size_t *size);

#endif /* ! _DEV_RAMDEV_H */
